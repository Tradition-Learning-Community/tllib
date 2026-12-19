from tl_experimental import *
from tl_experimental.scheduler import Work, run_works
from tl_experimental.guidance import Intervention


def test_real_learning_and_local_guidance():
    m, a, b = Master("M"), Disciple("A"), Disciple("B")
    s = TLSystem(Mission("Estimate"), Problem("Unknown relation"), master=m, disciples=[a,b])
    s.relate(m.id,[a.id,b.id])
    p = Practice(operations=OperationRef("tl_experimental.learning","fit_predict"),
                 model=OperationRef("sklearn.linear_model","LinearRegression"),
                 criterion=OperationRef("sklearn.metrics","mean_squared_error"),
                 configuration={"backend":"sklearn","model_parameters":{"fit_intercept":False}})
    s.add_object(p)
    r = Resources()
    for name, value in {"x_train":[[0],[1],[2]],"y_train":[1,3,5],
                        "x_eval":[[3],[4]],"y_eval":[7,9]}.items():
        r.add(name,value,shared=True)
    frame = PracticalFramework(("x_train","y_train","x_eval","y_eval"))
    def regulate(result, score):
        if score > 0.01:
            return Intervention(changes={"configuration":{"backend":"sklearn",
                                    "model_parameters":{"fit_intercept":True}}})
        return Intervention(stop=True)
    reports = run_works(s,[Work(PracticeInstance(p,a.id,frame),2,m,
                                lambda result: result.output["score"],regulate),
                           Work(PracticeInstance(p,b.id,frame),1)],r,Budget())
    assert all(report.error is None for report in reports)
    assert reports[0].results[0].output["score"] > 0.01
    assert reports[0].results[1].output["score"] < 1e-10
    assert reports[1].results[0].output["score"] > 0.01
    assert reports[0].results[1].output["model"] is not reports[1].results[0].output["model"]
    assert p.configuration["model_parameters"]["fit_intercept"] is False


def test_native_sklearn_shape_error():
    d = Disciple("D")
    s = TLSystem(Mission("E"),Problem("P"),disciples=[d])
    p = Practice(operations=OperationRef("tl_experimental.learning","fit_predict"),
                 model=OperationRef("sklearn.linear_model","LinearRegression"))
    s.add_object(p)
    r = Resources()
    for name,value in {"x_train":[1,2,3],"y_train":[1,2,3],
                       "x_eval":[[4]],"y_eval":[4]}.items():
        r.add(name,value,shared=True)
    report = run_works(s,[Work(PracticeInstance(p,d.id,PracticalFramework(
        ("x_train","y_train","x_eval","y_eval"))),1)],r,Budget())[0]
    assert report.error_type == "builtins.ValueError"
    assert "2D" in report.traceback
    assert "sklearn" in report.traceback
