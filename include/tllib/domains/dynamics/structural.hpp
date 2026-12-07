#pragma once
#include <tllib/shared/source_record.hpp>

namespace tllib::domains::dynamics {
using shared::SourceEntry;using shared::SymbolTable;
inline constexpr std::string_view science_path="maths/05-dynamics/dynamics.md";
namespace detail {
inline std::string source_id(std::string_view kind,unsigned n) {
  const auto num=std::to_string(n);return "TLC-"+std::string(kind)+"-DYNAMICS-"+std::string(3-num.size(),'0')+num;
}
inline std::string feature_id(unsigned n){return source_id("FC-05",n);}
inline core::Error error(unsigned n,std::string code,std::string message){
  const auto category=code=="UNRESOLVED_SCIENTIFIC_SEMANTICS"?core::ErrorCode::unavailable_capability:core::ErrorCode::invalid_argument;
  return shared::source_record_error(feature_id(n),std::move(code),std::move(message),category);
}
inline shared::SourceRecordMetadata metadata(unsigned n,std::string representation,std::vector<std::string> unresolved,shared::Traceability trace){
  auto id=feature_id(n);return {id,std::move(representation),std::move(unresolved),"TLC-PA-"+id+"-001",std::move(trace)};
}
inline bool trace_valid(const shared::Traceability& trace,unsigned n){
  if(trace.validate())return false;
  const auto id=feature_id(n);
  const std::array<std::string,8> paths{std::string(science_path),"registry/math-contracts/"+id+"/contract.yaml",
    "ir/"+id+"/ir.prototype.json","registry/optimized-ir/dynamics/"+id+"/ir.yaml",
    "registry/algorithms/dynamics/"+id+"/algorithm.yaml","registry/test-plans/"+id+"/test-plan.yaml",
    "registry/oracles/dynamics/"+id+"/oracle.yaml","registry/domain-finalization/dynamics/decision-required.yaml"};
  for(std::size_t i=0;i<paths.size();++i)if(std::none_of(trace.categories[i].begin(),trace.categories[i].end(),[&](const auto& r){return r.source_path==paths[i];}))return false;
  for(auto filename:{"module-specification.yaml","patterns.yaml"}){
    const auto path=std::string("registry/domain-finalization/dynamics/")+filename;
    if(std::none_of(trace.categories[7].begin(),trace.categories[7].end(),[&](const auto& r){return r.source_path==path;}))return false;
  }
  return true;
}
inline bool source_pair(const SourceEntry& e,unsigned object,unsigned relation){
  return e.source_object==source_id("SO",object)&&e.source_relation==source_id("SR",relation);
}
inline bool valid_symbols(const SymbolTable& symbols){
  return std::all_of(symbols.begin(),symbols.end(),[](const auto& p){return !p.first.empty()&&!p.second.validate();});
}
}
// No dynamics solver, trajectory or scientific state is represented here.
// Each named factory below validates only the assigned structural contract.
class StateCandidateRecord final {
 public:
  [[nodiscard]] static core::Result<StateCandidateRecord> create(std::vector<SourceEntry> components,
      shared::Traceability trace,bool execute=false){
    constexpr unsigned n=6;
    if(execute)return detail::error(n,"UNRESOLVED_SCIENTIFIC_SEMANTICS","No scientific state inference authorized");
    if(!detail::trace_valid(trace,n))return detail::error(n,"TYPE_SHAPE_MISMATCH","Missing source provenance");
    std::set<std::string> keys;
    for(const auto& e:components){
      bool object_known=false,relation_known=false;
      for(unsigned i=1;i<=13;++i)if(i!=8&&e.source_object==detail::source_id("SO",i))object_known=true;
      for(unsigned i=1;i<=12;++i)if(i!=7&&e.source_relation==detail::source_id("SR",i))relation_known=true;
      if(!object_known||!relation_known)return detail::error(n,"UNKNOWN_SOURCE_IDENTIFIER","Unknown state-candidate source");
      if(!shared::valid_source_entry(e,science_path)||e.identity!=e.source_object||!keys.insert(e.identity).second)
        return detail::error(n,"TYPE_SHAPE_MISMATCH","Invalid or repeated component key");
    }
    std::vector<std::string> unresolved;
    for(unsigned i=1;i<=12;++i)if(i!=7)unresolved.push_back(detail::source_id("UT",i));
    return StateCandidateRecord(detail::metadata(n,"StateCandidateRecord",std::move(unresolved),std::move(trace)),std::move(components));
  }
  [[nodiscard]] std::span<const SourceEntry> components()const & noexcept{return components_;}
  std::span<const SourceEntry> components()const &&=delete;
  [[nodiscard]] const shared::SourceRecordMetadata& metadata()const & noexcept{return metadata_;}
  const shared::SourceRecordMetadata& metadata()const &&=delete;
  [[nodiscard]] std::string canonical()const{return shared::detail::canonical_source_record(metadata_,components_);}
  [[nodiscard]] static core::Result<StateCandidateRecord> from_wire(std::string_view bytes){
    auto decoded=shared::detail::read_source_record(bytes,detail::feature_id(6));if(!decoded)return *decoded.error_if();
    auto record=std::move(decoded).take_value();if(!record.symbols.empty())return core::invalid("Unexpected symbol table");
    return shared::detail::verify_roundtrip(create(std::move(record.entries),std::move(record.provenance)),bytes);
  }
 private:
  StateCandidateRecord(shared::SourceRecordMetadata m,std::vector<SourceEntry> c):metadata_(std::move(m)),components_(std::move(c)){}
  shared::SourceRecordMetadata metadata_;std::vector<SourceEntry> components_;
};
class UnevaluatedStochasticEquation final {
 public:
  [[nodiscard]] static core::Result<UnevaluatedStochasticEquation> create(SourceEntry expression,SymbolTable symbols,
      shared::Traceability trace,bool execute=false){
    constexpr unsigned n=3;
    if(execute)return detail::error(n,"UNRESOLVED_SCIENTIFIC_SEMANTICS","Stochastic semantics remain unresolved");
    if(!detail::source_pair(expression,20,19)||!shared::symbols_bound(expression,symbols))return detail::error(n,"UNKNOWN_SOURCE_IDENTIFIER","Unknown expression source or symbol");
    if(!shared::valid_source_entry(expression,science_path)||!detail::valid_symbols(symbols)||!detail::trace_valid(trace,n)||expression.classification!=std::optional<std::string>("blocked_locally"))
      return detail::error(n,"TYPE_SHAPE_MISMATCH","Invalid stochastic expression carrier");
    return UnevaluatedStochasticEquation(detail::metadata(n,"UnevaluatedStochasticEquation",{"catalogue_blocked_locally","stochastic_semantics"},std::move(trace)),std::move(expression),std::move(symbols));
  }
  [[nodiscard]] const SourceEntry& expression()const & noexcept{return expression_;}
  const SourceEntry& expression()const &&=delete;
  [[nodiscard]] const shared::SourceRecordMetadata& metadata()const & noexcept{return metadata_;}
  const shared::SourceRecordMetadata& metadata()const &&=delete;
  [[nodiscard]] const SymbolTable& symbols()const & noexcept{return symbols_;}
  const SymbolTable& symbols()const &&=delete;
  [[nodiscard]] std::string canonical()const{return shared::detail::canonical_source_record(metadata_,std::span(&expression_,1),symbols_);}
  [[nodiscard]] static core::Result<UnevaluatedStochasticEquation> from_wire(std::string_view bytes){
    auto decoded=shared::detail::read_source_record(bytes,detail::feature_id(3));if(!decoded)return *decoded.error_if();
    auto record=std::move(decoded).take_value();if(record.entries.size()!=1)return core::invalid("Expected one stochastic expression");
    return shared::detail::verify_roundtrip(create(std::move(record.entries.front()),std::move(record.symbols),std::move(record.provenance)),bytes);
  }
 private:
  UnevaluatedStochasticEquation(shared::SourceRecordMetadata m,SourceEntry e,SymbolTable s):metadata_(std::move(m)),expression_(std::move(e)),symbols_(std::move(s)){}
  shared::SourceRecordMetadata metadata_;SourceEntry expression_;SymbolTable symbols_;
};
class UnclassifiedStateEvolutionNode final {
 public:
  [[nodiscard]] static core::Result<UnclassifiedStateEvolutionNode> create(SourceEntry expression,
      std::optional<shared::OpaqueValue> hint,shared::Traceability trace,bool execute=false){
    constexpr unsigned n=7;
    if(execute)return detail::error(n,"UNRESOLVED_SCIENTIFIC_SEMANTICS","State/evolution classification is not authorized");
    if(!detail::source_pair(expression,8,7))return detail::error(n,"UNKNOWN_SOURCE_IDENTIFIER","Unknown expression source");
    if(!shared::valid_source_entry(expression,science_path)||!detail::trace_valid(trace,n)||(hint&&hint->validate())||
      (expression.classification&&*expression.classification!="unresolved"))return detail::error(n,"TYPE_SHAPE_MISMATCH","Invalid expression or hint");
    return UnclassifiedStateEvolutionNode(detail::metadata(n,"UnclassifiedStateEvolutionNode",{"TLC-UT-DYNAMICS-007","state_vs_evolution_boundary"},std::move(trace)),std::move(expression),std::move(hint));
  }
  [[nodiscard]] static constexpr std::string_view classification()noexcept{return "unresolved";}
  [[nodiscard]] const SourceEntry& expression()const & noexcept{return expression_;}
  const SourceEntry& expression()const &&=delete;
  [[nodiscard]] const std::optional<shared::OpaqueValue>& hint()const & noexcept{return hint_;}
  const std::optional<shared::OpaqueValue>& hint()const &&=delete;
  [[nodiscard]] const shared::SourceRecordMetadata& metadata()const & noexcept{return metadata_;}
  const shared::SourceRecordMetadata& metadata()const &&=delete;
  [[nodiscard]] std::string canonical()const{
    shared::wire::Writer w(metadata_.feature_id);w.add(metadata_.canonical());w.add(expression_.canonical());
    w.optional(hint_?std::optional<std::string>(hint_->canonical()):std::nullopt);return std::move(w.data);
  }
  [[nodiscard]] static core::Result<UnclassifiedStateEvolutionNode> from_wire(std::string_view bytes){
    const auto id=detail::feature_id(7);auto decoded=shared::wire::decode(bytes,id);if(!decoded)return *decoded.error_if();
    const auto& f=*decoded.value_if();if(f.size()<6)return core::invalid("Truncated state/evolution descriptor");
    auto trace=shared::detail::read_source_metadata(f[3],id);auto entry=shared::detail::read_source_entry(f[4]);
    if(!trace||!entry)return core::invalid("Invalid state/evolution descriptor");
    std::size_t pos=5;std::optional<std::string> hint_bytes;std::optional<shared::OpaqueValue> hint;
    if(!shared::wire::read_optional(f,pos,hint_bytes)||pos!=f.size())return core::invalid("Invalid hint transport");
    if(hint_bytes){auto value=shared::wire::read_opaque(*hint_bytes);if(!value)return *value.error_if();hint=std::move(value).take_value();}
    return shared::detail::verify_roundtrip(create(std::move(entry).take_value(),std::move(hint),std::move(trace).take_value()),bytes);
  }

 private:
  UnclassifiedStateEvolutionNode(shared::SourceRecordMetadata m,SourceEntry e,std::optional<shared::OpaqueValue> h):metadata_(std::move(m)),expression_(std::move(e)),hint_(std::move(h)){}
  shared::SourceRecordMetadata metadata_;SourceEntry expression_;std::optional<shared::OpaqueValue> hint_;
};
class DynamicsBundle final {
 public:
  [[nodiscard]] static core::Result<DynamicsBundle> create(std::vector<SourceEntry> equations,SymbolTable symbols,
      shared::Traceability trace,bool execute=false){
    constexpr unsigned n=2;
    if(execute)return detail::error(n,"UNRESOLVED_SCIENTIFIC_SEMANTICS","Equation integration is not authorized");
    if(!detail::trace_valid(trace,n)||!detail::valid_symbols(symbols))return detail::error(n,"TYPE_SHAPE_MISMATCH","Invalid bundle evidence");
    constexpr std::array<unsigned,8> objects{16,17,18,19,21,22,25,26};
    for(const auto& e:equations){
      if(std::none_of(objects.begin(),objects.end(),[&](unsigned i){return detail::source_pair(e,i,i-1);})||!shared::symbols_bound(e,symbols))return detail::error(n,"UNKNOWN_SOURCE_IDENTIFIER","Unknown equation source or symbol");
      if(!shared::valid_source_entry(e,science_path)||!e.classification||e.classification->empty())return detail::error(n,"TYPE_SHAPE_MISMATCH","Invalid equation carrier");
    }
    return DynamicsBundle(detail::metadata(n,"DynamicsBundle[OpaqueEquation]",{"types_initial_conditions_stochastic_details","solver_and_discretization"},std::move(trace)),std::move(equations),std::move(symbols));
  }
  [[nodiscard]] std::span<const SourceEntry> equations()const & noexcept{return equations_;}
  std::span<const SourceEntry> equations()const &&=delete;
  [[nodiscard]] const shared::SourceRecordMetadata& metadata()const & noexcept{return metadata_;}
  const shared::SourceRecordMetadata& metadata()const &&=delete;
  [[nodiscard]] const SymbolTable& symbols()const & noexcept{return symbols_;}
  const SymbolTable& symbols()const &&=delete;
  [[nodiscard]] std::string canonical()const{return shared::detail::canonical_source_record(metadata_,equations_,symbols_);}
  [[nodiscard]] static core::Result<DynamicsBundle> from_wire(std::string_view bytes){
    auto decoded=shared::detail::read_source_record(bytes,detail::feature_id(2));if(!decoded)return *decoded.error_if();
    auto record=std::move(decoded).take_value();
    return shared::detail::verify_roundtrip(create(std::move(record.entries),std::move(record.symbols),std::move(record.provenance)),bytes);
  }
 private:
  DynamicsBundle(shared::SourceRecordMetadata m,std::vector<SourceEntry> e,SymbolTable s):metadata_(std::move(m)),equations_(std::move(e)),symbols_(std::move(s)){}
  shared::SourceRecordMetadata metadata_;std::vector<SourceEntry> equations_;SymbolTable symbols_;
};
} // namespace tllib::domains::dynamics
