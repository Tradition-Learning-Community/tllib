#pragma once
#include <charconv>
#include <tllib/shared/contracts.hpp>

namespace tllib::shared::wire {

inline bool parse_count(std::string_view field, std::size_t& output) {
  if (field.empty() || (field.size() > 1 && field.front() == '0'))
    return false;
  const auto [end, code] = std::from_chars(field.data(), field.data() + field.size(), output);
  return code == std::errc{} && end == field.data() + field.size();
}

inline bool read_optional(const std::vector<std::string>& fields, std::size_t& pos,
                          std::optional<std::string>& result) {
  if (pos >= fields.size())
    return false;
  const auto& present = fields[pos++];
  if (present == "0") {
    result.reset();
    return true;
  }
  if (present != "1" || pos >= fields.size())
    return false;
  result = fields[pos++];
  return true;
}

inline core::Result<shared::ScientificReference> read_reference(std::string_view bytes) {
  const auto decoded = shared::wire::decode(bytes, "TLC-HC-SCIENTIFIC-REFERENCE");
  if (!decoded)
    return *decoded.error_if();
  const auto& fields = *decoded.value_if();
  if (fields.size() < 8)
    return core::invalid("Truncated scientific reference");
  std::size_t pos = 3;
  shared::ScientificReference result;
  result.source_path = fields[pos++];
  if (!read_optional(fields, pos, result.object_id) ||
      !read_optional(fields, pos, result.section) ||
      !read_optional(fields, pos, result.subsection) || pos >= fields.size()) {
    return core::invalid("Malformed scientific reference");
  }
  const auto has_range = fields[pos++];
  if (has_range == "1") {
    if (fields.size() - pos < 2)
      return core::invalid("Truncated source range");
    std::size_t start = 0;
    std::size_t end = 0;
    if (!parse_count(fields[pos++], start) || !parse_count(fields[pos++], end))
      return core::invalid("Invalid source range");
    result.line_range = shared::LineRange{start, end};
  } else if (has_range != "0") {
    return core::invalid("Invalid source range marker");
  }
  if (!read_optional(fields, pos, result.source_commit) || pos != fields.size() ||
      result.validate() || result.canonical() != bytes) {
    return core::invalid("Invalid scientific reference");
  }
  return result;
}

inline core::Result<shared::OpaqueValue> read_opaque(std::string_view bytes) {
  const auto decoded = shared::wire::decode(bytes, "TLC-HC-OPAQUE-VALUE");
  if (!decoded)
    return *decoded.error_if();
  const auto& fields = *decoded.value_if();
  if (fields.size() < 7)
    return core::invalid("Truncated opaque evidence");
  shared::OpaqueValue result;
  result.semantic_type_id = fields[3];
  result.payload = fields[4];
  auto source = read_reference(fields[5]);
  if (!source)
    return *source.error_if();
  result.source_reference = std::move(*source.value_if());
  std::size_t pos = 6;
  if (!read_optional(fields, pos, result.encoding) || pos != fields.size() || result.validate() ||
      result.canonical() != bytes) {
    return core::invalid("Invalid opaque evidence");
  }
  return result;
}

inline core::Result<shared::Traceability> read_traceability(std::string_view bytes) {
  const auto decoded = shared::wire::decode(bytes, "TLC-HC-TRACEABILITY");
  if (!decoded)
    return *decoded.error_if();
  const auto& fields = *decoded.value_if();
  std::size_t pos = 3;
  shared::Traceability result;
  for (auto& refs : result.categories) {
    std::size_t count = 0;
    if (pos >= fields.size() || !parse_count(fields[pos++], count) || count > fields.size() - pos) {
      return core::invalid("Invalid traceability collection size");
    }
    for (std::size_t i = 0; i < count; ++i) {
      auto reference = read_reference(fields[pos++]);
      if (!reference)
        return *reference.error_if();
      refs.push_back(std::move(*reference.value_if()));
    }
  }
  if (pos != fields.size() || result.validate() || result.canonical() != bytes) {
    return core::invalid("Invalid traceability");
  }
  return result;
}

inline Result<UnresolvedItem> read_unresolved(std::string_view bytes) {
  auto decoded = decode(bytes, "TLC-HC-UNRESOLVED-ITEM");
  if (!decoded)
    return *decoded.error_if();
  const auto& fields = *decoded.value_if();
  if (fields.size() != 8)
    return core::invalid("Malformed unresolved item");
  auto source = read_reference(fields[5]);
  auto status = unresolved_status(fields[7]);
  if (!source || !status)
    return core::invalid("Malformed unresolved source or status");
  UnresolvedItem result{fields[3], fields[4], std::move(source).take_value(), fields[6],
                        *status.value_if()};
  if (result.validate() || result.canonical() != bytes)
    return core::invalid("Invalid unresolved item");
  return result;
}

} // namespace tllib::shared::wire
