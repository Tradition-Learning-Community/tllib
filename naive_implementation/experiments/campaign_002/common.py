from pathlib import Path
from dataclasses import dataclass
import hashlib, json, time
import numpy as np
from scipy.ndimage import sobel, shift, rotate
from sklearn.decomposition import PCA
from sklearn.neighbors import KNeighborsClassifier
from sklearn.tree import DecisionTreeClassifier
from sklearn.ensemble import RandomForestClassifier
from sklearn.metrics import accuracy_score, f1_score, confusion_matrix
try:
    import torch
    from torch import nn
except ImportError:
    torch = nn = None

class DataRepository:
    def __init__(self, root):
        root=Path(root); self.manifest=json.loads((root/'data/manifest.json').read_text())
        p=root/'data/prepared/fashion_mnist.npz'
        if hashlib.sha256(p.read_bytes()).hexdigest()!=self.manifest['prepared_sha256']: raise ValueError('Invalid dataset')
        with np.load(p,allow_pickle=False) as z:
            self._data={k:z[k] for k in ('images','labels','train_indices','validation_indices')}
        for a in self._data.values(): a.flags.writeable=False
    def subset(self,n,seed=0):
        pool=self._data['train_indices']; y=self._data['labels']; rng=np.random.default_rng(seed)
        if not 10<=n<=len(pool) or n%10: raise ValueError('Balanced size required')
        pool_labels=y[pool]
        counts=[int(np.count_nonzero(pool_labels==c)) for c in range(10)]
        if min(counts)<n//10: raise ValueError('Insufficient balanced training observations')
        return np.sort(np.concatenate([rng.permutation(pool[pool_labels==c])[:n//10] for c in range(10)]))
    @property
    def training_pool_size(self):
        return len(self._data['train_indices'])
    def training(self,ids):
        ids=np.asarray(ids,dtype=int)
        if not np.isin(ids,self._data['train_indices']).all(): raise ValueError('Not training IDs')
        return self._data['images'][ids],self._data['labels'][ids]
    def validation(self):
        i=self._data['validation_indices']; return self._data['images'][i],self._data['labels'][i]
    def final_test(self): raise PermissionError('Independent test unavailable in learning repository')

@dataclass(frozen=True)
class Preprocessing:
    mode:str='pixels'
    translation:tuple=(0,0)
    region:tuple=(0,28,0,28)
    resolution:int=28
    rotation:float=0
    flip:bool=False
    pca_components:int=0
    def transform(self,images):
        x=np.asarray(images,dtype=np.float32)/255
        if self.translation!=(0,0): x=shift(x,(0,*self.translation),order=0,mode='constant',cval=0)
        if self.rotation: x=rotate(x,self.rotation,axes=(1,2),reshape=False,order=1,mode="constant",cval=0)
        if self.flip: x=x[:,:,::-1].copy()
        a,b,c,d=self.region; x=x[:,a:b,c:d]
        if self.resolution not in (7,14,28): raise ValueError("Unsupported resolution")
        if self.resolution!=28:
            if x.shape[1:]!=(28,28): raise ValueError("Reduction requires full image")
            r=self.resolution; k=28//r; x=x.reshape(-1,r,k,r,k).mean((2,4))
        if self.mode not in ('pixels','edges','combined'): raise ValueError(self.mode)
        if self.mode!='pixels':
            e=np.hypot(sobel(x,axis=1),sobel(x,axis=2))/np.sqrt(32)
            return e[:,None] if self.mode=='edges' else np.stack([x,e],axis=1)
        return x[:,None]

@dataclass(frozen=True)
class ModelConfig:
    kind:str='mlp'
    k:int=3
    metric:str='euclidean'
    depth:int=10
    trees:int=30
    hidden:tuple=(64,)
    filters:tuple=(8,16)
    kernel:int=3
    activation:str='relu'
    dropout:float=0.
    optimizer:str='adam'
    lr:float=.001
    batch:int=32
    epochs:int=5
    seed:int=0

class NeuralClassifier(nn.Module if nn is not None else object):
    def __init__(self,cfg,shape):
        if nn is None: raise RuntimeError("PyTorch required for neural classifiers")
        super().__init__(); act={'relu':nn.ReLU,'tanh':nn.Tanh}[cfg.activation]; layers=[]
        if cfg.kind=='cnn':
            channels=shape[0]
            for f in cfg.filters:
                layers.extend([nn.Conv2d(channels,f,cfg.kernel,padding=cfg.kernel//2),act(),nn.MaxPool2d(2)]); channels=f
        layers.append(nn.Flatten()); body=nn.Sequential(*layers)
        with torch.no_grad(): width=body(torch.zeros(1,*shape)).shape[1]
        head=[]
        for h in cfg.hidden: head.extend([nn.Linear(width,h),act(),nn.Dropout(cfg.dropout)]); width=h
        self.net=nn.Sequential(body,*head,nn.Linear(width,10))
    def forward(self,x): return self.net(x)

class Classifier:
    def __init__(self,config,preprocessing=Preprocessing()):
        self.config=config; self.preprocessing=preprocessing; self.model=None; self.optimizer=None; self.pca=None
    def fit(self,images,labels,continue_training=False,on_batch=None):
        c=self.config; x=self.preprocessing.transform(images); y=np.asarray(labels,dtype=np.int64)
        if self.preprocessing.pca_components:
            if c.kind=='cnn': raise ValueError('PCA does not preserve spatial layout')
            flat=x.reshape(len(x),-1)
            if not continue_training:
                self.pca=PCA(n_components=self.preprocessing.pca_components,svd_solver='full').fit(flat)
            if self.pca is None: raise ValueError('Missing fitted PCA')
            x=self.pca.transform(flat).astype(np.float32)
        if c.kind in ('knn','tree','forest'):
            if continue_training: raise ValueError('This estimator requires refitting')
            self.model={'knn':lambda:KNeighborsClassifier(n_neighbors=c.k,metric=c.metric,n_jobs=1),'tree':lambda:DecisionTreeClassifier(max_depth=c.depth,random_state=c.seed),'forest':lambda:RandomForestClassifier(n_estimators=c.trees,max_depth=c.depth,random_state=c.seed,n_jobs=1)}[c.kind]()
            if on_batch: on_batch(np.arange(len(x)))
            self.model.fit(x.reshape(len(x),-1),y)
        elif c.kind in ('mlp','cnn'):
            if torch is None: raise RuntimeError('PyTorch required for neural classifiers')
            torch.set_num_threads(2); torch.manual_seed(c.seed)
            if not continue_training or self.model is None:
                self.model=NeuralClassifier(c,x.shape[1:]); self.optimizer={'adam':torch.optim.Adam,'sgd':torch.optim.SGD}[c.optimizer](self.model.parameters(),lr=c.lr)
            self.model.train(); gen=torch.Generator().manual_seed(c.seed)
            for _ in range(c.epochs):
                for ids in torch.randperm(len(x),generator=gen).split(c.batch):
                    if on_batch: on_batch(ids.numpy())
                    self.optimizer.zero_grad(); loss=nn.functional.cross_entropy(self.model(torch.from_numpy(x[ids.numpy()])),torch.from_numpy(y[ids.numpy()])); loss.backward(); self.optimizer.step()
        else: raise ValueError(c.kind)
        return self
    def predict_proba(self,images):
        x=self.preprocessing.transform(images)
        if self.pca is not None: x=self.pca.transform(x.reshape(len(x),-1)).astype(np.float32)
        if self.config.kind in ('mlp','cnn'):
            self.model.eval()
            with torch.no_grad(): return torch.cat([self.model(b).softmax(1) for b in torch.from_numpy(x).split(256)]).numpy()
        p=self.model.predict_proba(x.reshape(len(x),-1)); out=np.zeros((len(x),10)); out[:,self.model.classes_]=p; return out
    def predict(self,images): return self.predict_proba(images).argmax(1)
    def transfer_from(self,other):
        import copy
        if self.config.kind not in ('mlp','cnn') or self.config.kind!=other.config.kind or self.preprocessing!=other.preprocessing: raise ValueError('Incompatible transfer')
        fields=("hidden","filters","kernel","activation","dropout")
        if any(getattr(self.config,k)!=getattr(other.config,k) for k in fields) or other.model is None: raise ValueError("Incompatible architecture")
        self.pca=copy.deepcopy(other.pca)
        self.model=copy.deepcopy(other.model); self.optimizer={'adam':torch.optim.Adam,'sgd':torch.optim.SGD}[self.config.optimizer](self.model.parameters(),lr=self.config.lr)
        return self

class Ensemble:
    def __init__(self,models,weights=None):
        self.models=tuple(models); self.weights=np.ones(len(self.models)) if weights is None else np.asarray(weights,dtype=float)
        if not self.models or self.weights.shape!=(len(self.models),) or not np.isfinite(self.weights).all() or (self.weights<0).any() or self.weights.sum()<=0: raise ValueError("Invalid weights")
    def predict_proba(self,images): return np.average([m.predict_proba(images) for m in self.models],axis=0,weights=self.weights)
    def predict(self,images): return self.predict_proba(images).argmax(1)

class Evaluator:
    @staticmethod
    def evaluate(model,images,labels):
        t=time.perf_counter(); p=model.predict(images)
        return {'accuracy':accuracy_score(labels,p),'f1_macro':f1_score(labels,p,labels=np.arange(10),average='macro',zero_division=0),'confusion':confusion_matrix(labels,p,labels=np.arange(10)).tolist(),'prediction_seconds':time.perf_counter()-t}

class Catalog:
    transformations={"resolution":(28,14,7),"mode":("pixels","edges","combined"),"rotation":(-10,-5,0,5,10),"flip":(False,True),"pca_components":(0,16,32,64,128,196)}
    algorithms=('KNN','CART','bagging','backpropagation','SGD','Adam','Sobel','softmax','argmax')
    models=('knn','tree','forest','mlp','cnn')
    architectures=('dense','convolutional','tree','parallel')
    mechanisms=('memorization','tree construction','parameter adjustment','internal representations','transfer','ensemble','structural adaptation by new configuration')
    configurations={'k':(1,3,5,7),'metric':('euclidean','manhattan'),'depth':(5,10,20),'trees':(10,30,50),'hidden_units':(32,64,128),'hidden_layers':(1,2),'filters':(8,16,32),'conv_layers':(1,2),'kernel':(3,5),'activation':('relu','tanh'),'optimizer':('sgd','adam'),'lr':(.001,.01),'batch':(16,32,64),'epochs':(5,10,20),'dropout':(0,.2)}
    knowledge=('Spatial pixel organization','Local intensity changes may indicate edges','Small translations may preserve class','Regions may be complementary','Within-class variation','Between-class shared characteristics')
    @staticmethod
    def create(config,preprocessing=Preprocessing()): return Classifier(config,preprocessing)
