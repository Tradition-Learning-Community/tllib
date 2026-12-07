#include <tllib/domains/dynamics/structural.hpp>
#include <tllib/domains/values/symbolic.hpp>
#include <cassert>
using namespace tllib;
namespace dyn=domains::dynamics;namespace val=domains::values;
using shared::SourceEntry;using shared::OpaqueValue;
shared::ScientificReference ref(std::string path,std::optional<std::string> id={}){return {std::move(path),std::move(id),{},{},"8d45656a9384c437bc972e0414735e2b689617c2",{}};}
shared::Traceability trace(std::string_view domain,std::string id){
  const bool d=domain=="dynamics";std::string base="registry/domain-finalization/"+std::string(domain)+"/";
  shared::Traceability t;std::array<std::string,8> paths{d?std::string(dyn::science_path):std::string(val::science_path),
    "registry/math-contracts/"+id+"/contract.yaml",d?"ir/"+id+"/ir.prototype.json":"registry/ir/"+id+"/ir.yaml",
    "registry/optimized-ir/"+std::string(domain)+"/"+id+"/ir.yaml","registry/algorithms/"+std::string(domain)+"/"+id+"/algorithm.yaml",
    "registry/test-plans/"+id+"/test-plan.yaml","registry/oracles/"+std::string(domain)+"/"+id+"/oracle.yaml",base+"decision-required.yaml"};
  for(std::size_t i=0;i<paths.size();++i)t.categories[i].push_back(ref(paths[i]));
  for(auto file:{"module-specification.yaml","patterns.yaml"})t.categories[7].push_back(ref(base+file));
  if(!d)t.categories[7].push_back(ref(base+"feature-status.yaml"));
  return t;
}
SourceEntry entry(bool d,unsigned obj,unsigned rel,std::string role,std::string identity){
  auto o=d?dyn::detail::source_id("SO",obj):val::detail::source_id("SO",obj);
  auto r=d?dyn::detail::source_id("SR",rel):val::detail::source_id("SR",rel);
  return {std::move(identity),std::move(role),o,r,{"opaque",std::string("x\0-y",4),ref(d?std::string(dyn::science_path):std::string(val::science_path),o),"binary"},{}, {}};
}
template<class T>void code(const core::Result<T>& r,std::string_view expected){assert(!r&&r.error_if()->stable_code==expected);}
template<class T>void roundtrip(const core::Result<T>& r){assert(r);auto b=r.value_if()->canonical();auto c=T::from_wire(b);assert(c&&c.value_if()->canonical()==b);assert(!T::from_wire(b.substr(0,b.size()-1)));}
void vround(const core::Result<val::ValueSymbolicRecord>& r){assert(r);auto b=r.value_if()->canonical();auto id=r.value_if()->metadata().feature_id;auto c=val::ValueSymbolicRecord::from_wire(b,id);assert(c&&c.value_if()->canonical()==b);assert(!val::ValueSymbolicRecord::from_wire(b.substr(0,b.size()-1),id));}
void dynamics(unsigned n){
  auto t=trace("dynamics",dyn::detail::feature_id(n));
  if(n==2){std::vector<SourceEntry> e;for(unsigned i:{26u,16u,21u,17u,18u,19u,22u,25u}){auto a=entry(true,i,i-1,"equation",std::to_string(i));a.classification="source-classification";e.push_back(std::move(a));}
    auto r=dyn::DynamicsBundle::create(e,{},t);roundtrip(r);assert(r.value_if()->equations()[0].source_object==e[0].source_object);roundtrip(dyn::DynamicsBundle::create({}, {},t));
    e[0].symbol_references={"unbound"};code(dyn::DynamicsBundle::create(e,{},t),"UNKNOWN_SOURCE_IDENTIFIER");code(dyn::DynamicsBundle::create(e,{},t,true),"UNRESOLVED_SCIENTIFIC_SEMANTICS");}
  else if(n==3){auto e=entry(true,20,19,"expression","20");e.classification="blocked_locally";auto r=dyn::UnevaluatedStochasticEquation::create(e,{},t);roundtrip(r);assert(r.value_if()->expression().value.payload==e.value.payload);assert(r.value_if()->metadata().unresolved.size()==2);code(dyn::UnevaluatedStochasticEquation::create(e,{},t,true),"UNRESOLVED_SCIENTIFIC_SEMANTICS");e.source_object="unknown";code(dyn::UnevaluatedStochasticEquation::create(e,{},t),"UNKNOWN_SOURCE_IDENTIFIER");}
  else if(n==6){auto e=entry(true,2,1,"component",dyn::detail::source_id("SO",2));auto r=dyn::StateCandidateRecord::create({e},t);roundtrip(r);assert(r.value_if()->components().size()==1&&r.value_if()->metadata().unresolved.size()==11);roundtrip(dyn::StateCandidateRecord::create({},t));code(dyn::StateCandidateRecord::create({e,e},t),"TYPE_SHAPE_MISMATCH");code(dyn::StateCandidateRecord::create({e},t,true),"UNRESOLVED_SCIENTIFIC_SEMANTICS");}
  else if(n==7){auto e=entry(true,8,7,"expression","8");auto r=dyn::UnclassifiedStateEvolutionNode::create(e,e.value,t);roundtrip(r);assert(r.value_if()->classification()=="unresolved"&&r.value_if()->hint()->payload==e.value.payload);roundtrip(dyn::UnclassifiedStateEvolutionNode::create(e,{},t));code(dyn::UnclassifiedStateEvolutionNode::create(e,{},t,true),"UNRESOLVED_SCIENTIFIC_SEMANTICS");}
  else assert(false);
}
void values(unsigned n){using V=val::ValueSymbolicRecord;auto t=trace("values",val::detail::feature_id(n));
  if(n==1){auto a=entry(false,38,37,"axiom","a"),b=entry(false,38,37,"axiom","b");auto r=V::compile_axiomatic_foundation_constraint_ast({b,a},t);vround(r);assert(r.value_if()->entries()[0].identity=="b");code(V::compile_axiomatic_foundation_constraint_ast({},t),"VALUES_EMPTY_STATEMENT_SET");code(V::compile_axiomatic_foundation_constraint_ast({a,a},t),"VALUES_DUPLICATE_STATEMENT_IDENTIFIER");a.source_object="other";code(V::compile_axiomatic_foundation_constraint_ast({a},t),"VALUES_UNKNOWN_SOURCE_IDENTIFIER");}
  else if(n==3){std::vector<SourceEntry> e{entry(false,93,92,"short_term","1"),entry(false,95,94,"context_orientation","2"),entry(false,96,95,"context_hierarchy","3"),entry(false,99,98,"group_impact","4")};vround(V::assemble_admissible_value_dynamics_ast(e,{},t));e[0].symbol_references={"lambda"};code(V::assemble_admissible_value_dynamics_ast(e,{},t),"VALUES_UNBOUND_SYMBOL");shared::SymbolTable s{{"lambda",e[0].value}};vround(V::assemble_admissible_value_dynamics_ast(e,s,t));e.push_back(e[0]);code(V::assemble_admissible_value_dynamics_ast(e,s,t),"VALUES_DUPLICATE_EQUATION_ROLE");}
  else if(n==4){std::vector<SourceEntry> e{entry(false,94,93,"consolidation","1"),entry(false,98,97,"motivation","2"),entry(false,101,100,"collective_feedback","3")};for(auto& a:e)a.classification="source-local-blocker";vround(V::assemble_deferred_value_dynamics_ast(e,t));e[0].role="motivation";code(V::assemble_deferred_value_dynamics_ast(e,t),"VALUES_SOURCE_ROLE_MISMATCH");e.erase(e.begin());code(V::assemble_deferred_value_dynamics_ast(e,t),"VALUES_MISSING_REQUIRED_ROLE");}
  else if(n==6){auto a=entry(false,97,96,"decision","1"),b=entry(false,100,99,"collective","2");vround(V::assemble_value_transformation_ast({a,b},{},t));code(V::assemble_value_transformation_ast({a},{},t),"VALUES_MISSING_TRANSFORMATION_BRANCH");a.role="collective";code(V::assemble_value_transformation_ast({a,b},{},t),"VALUES_BRANCH_SOURCE_MISMATCH");}
  else if(n==8){auto c=entry(false,41,40,"claim","1");vround(V::compile_fundamental_principle_invariant(c.value,c.value,c,t));code(V::compile_fundamental_principle_invariant(c.value,{},c,t),"VALUES_MISSING_PRINCIPLE_REFERENCE");code(V::compile_fundamental_principle_invariant(c.value,c.value,c,t,true),"UNRESOLVED_SCIENTIFIC_SEMANTICS");}
  else if(n==9){auto c=entry(false,51,50,"claim","1");vround(V::compile_partial_invariance_predicate(c.value,c.value,c,t));code(V::compile_partial_invariance_predicate(c.value,{},c,t),"VALUES_MISSING_RADIUS_SYMBOL");code(V::compile_partial_invariance_predicate(c.value,c.value,{},t),"VALUES_MISSING_ORDER_CLAIM");}
  else if(n==10){std::vector<SourceEntry> e;for(auto role:{"integration","context","motivation","hierarchy","invariance"})e.push_back(entry(false,3,2,role,role));auto r=V::assemble_essential_property_predicates(e,t);vround(r);assert(r.value_if()->entries()[0].role=="invariance");e.push_back(e.front());code(V::assemble_essential_property_predicates(e,t),"VALUES_DUPLICATE_PROPERTY_KIND");e.resize(4);code(V::assemble_essential_property_predicates(e,t),"VALUES_MISSING_PROPERTY_KIND");}
  else if(n==11){auto a=entry(false,17,16,"measure","m");vround(V::declare_quantitative_measure_catalog({a},t));code(V::declare_quantitative_measure_catalog({a,a},t),"VALUES_DUPLICATE_MEASURE_IDENTIFIER");a.value.source_reference.source_path.clear();code(V::declare_quantitative_measure_catalog({a},t),"VALUES_MISSING_MEASURE_PROVENANCE");}
  else if(n==13){std::vector<SourceEntry> e{entry(false,9,8,"professional","1"),entry(false,43,42,"decision_weight","2"),entry(false,46,45,"transmission_system","3"),entry(false,73,72,"numeric","4")};vround(V::bind_value_function_operator_descriptors(e,t));code(V::bind_value_function_operator_descriptors(e,t,true),"UNRESOLVED_SCIENTIFIC_SEMANTICS");e.pop_back();code(V::bind_value_function_operator_descriptors(e,t),"VALUES_MISSING_OPERATOR_ROLE");}
  else assert(false);
}
int main(int argc,char** argv){assert(argc==3);if(std::string_view(argv[1])=="dynamics")dynamics(static_cast<unsigned>(std::stoul(argv[2])));else values(static_cast<unsigned>(std::stoul(argv[2])));}
