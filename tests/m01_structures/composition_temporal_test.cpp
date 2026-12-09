#ifdef TLLIB_EVIDENCE_COMMIT
#include "../acceptance_evidence.hpp"
#endif
#include <array>
#include <cassert>
#include <limits>
#include <string>
#include <thread>
#include <tllib/core/composition.hpp>
#include <tllib/core/numeric_representation.hpp>
#include <tllib/core/operation_contract.hpp>
#include <tllib/core/temporal.hpp>
#include <type_traits>
using namespace tllib::core;
int main(int argc, char** argv) {
  assert(argc == 2);
  const std::string name = argv[1];
  if (name == "selection") {
    const std::array<std::size_t, 4> indices{2, 0, 2, 1};
    auto selected = select_indices(3, indices);
    assert(selected &&
           *selected.value_if() == std::vector<std::size_t>(indices.begin(), indices.end()));
    assert(!select_indices(2, indices));
    assert(select_indices(0, {}));
  } else if (name == "products") {
    static_assert(!std::is_same_v<BlockProduct, TensorProduct>);
    const auto block = coordinate_count(BlockProduct{{3, 4}});
    const auto tensor = coordinate_count(TensorProduct{{3, 4}});
    assert(block && *block.value_if() == 7);
    assert(tensor && *tensor.value_if() == 12);
    const auto max = std::numeric_limits<std::size_t>::max();
    assert(!coordinate_count(BlockProduct{{max, 1}}));
    assert(!coordinate_count(TensorProduct{{max, 2}}));
    auto zero = coordinate_count(TensorProduct{{max, 2, 0}});
    assert(zero && *zero.value_if() == 0);
#ifdef TLLIB_EVIDENCE_COMMIT
    tllib::test::emit_acceptance("AF12-T05", "m01_products");
#endif
  } else if (name == "compatibility") {
    const SpaceSignature space{"space/A", "basis/1", "domain/A", "unit/1", "convention/A"};
    const RepresentationSignature a{space, {2, 2}, "float64"};
    assert(require_same_representation(a, a));
    auto other = a;
    other.space.basis = "basis/2";
    assert(!require_same_representation(a, other));
    other = a;
    other.space.space = "space/B";
    assert(!require_same_representation(a, other));
    other = a;
    other.space.domain = "domain/B";
    assert(!require_same_representation(a, other));
    other = a;
    other.space.unit = "unit/2";
    assert(!require_same_representation(a, other));
    other = a;
    other.space.convention = "convention/B";
    assert(!require_same_representation(a, other));
    other = a;
    other.shape = {4};
    assert(!require_same_representation(a, other));
    other = a;
    other.scalar_type = "int32";
    assert(!require_same_representation(a, other));
    other = a;
    other.space.basis.clear();
    assert(!require_same_representation(other, other));

    // AF13-T08: same-shaped actual buffers, but no implicit scientific passage.
    const std::array<double, 4> left{1, 2, 3, 4}, right{5, 6, 7, 8};
    const std::array<std::size_t, 2> shape{2, 2};
    const std::array<std::ptrdiff_t, 2> strides{2 * sizeof(double), sizeof(double)};
    auto av = ArrayView::create(std::as_bytes(std::span(left)), 0, DType::float64, shape, strides);
    auto bv = ArrayView::create(std::as_bytes(std::span(right)), 0, DType::float64, shape, strides);
    assert(av && bv);
    auto foreign = space;
    foreign.space = "space/B";
    auto ad = describe_array(*av.value_if(), space, {"row", "column"});
    auto bd = describe_array(*bv.value_if(), foreign, {"row", "column"});
    assert(ad && bd);
    const auto& as = ad.value_if()->signature;
    const auto& bs = bd.value_if()->signature;
    assert(as.shape == bs.shape && as.scalar_type == bs.scalar_type);
    const RepresentationSignature output{space, {4, 2}, "float64", {"row", "column"}};
    const OperationContract expected{"explicit-test-concatenation",
                                     {{"left", as}, {"right", as}},
                                     {},
                                     {{"output", output}},
                                     OperationEffect::pure};
    auto actual = expected;
    actual.inputs[1].representation = bs;
    int calls = 0;
    auto concatenate = [&]() -> Result<std::vector<double>> {
      ++calls;
      std::vector<double> out(left.begin(), left.end());
      out.insert(out.end(), right.begin(), right.end());
      return out;
    };
    auto refused = invoke_local_pure<std::vector<double>>(expected, actual, {}, concatenate);
    assert(!refused && !refused.value_if() &&
           refused.error_if()->code == ErrorCode::invalid_domain);
    assert(calls == 0);
    actual = expected;
    actual.inputs[1].representation.axes = {"column", "row"};
    refused = invoke_local_pure<std::vector<double>>(expected, actual, {}, concatenate);
    assert(!refused && !refused.value_if() && calls == 0);
    actual.inputs[1].representation.axes.clear();
    assert(!invoke_local_pure<std::vector<double>>(expected, actual, {}, concatenate) &&
           calls == 0);
    assert(!describe_array(*bv.value_if(), space, {"row"}));
    assert(!describe_array(*bv.value_if(), space, {"row", ""}));
    assert(!require_array(*bv.value_if(), space, as));
    assert(require_array(*bv.value_if(), space, as, {}, false, {"row", "column"}));
    auto accepted = invoke_local_pure<std::vector<double>>(expected, expected, {}, concatenate);
    assert(accepted && calls == 1);
    assert(*accepted.value_if() == std::vector<double>({1, 2, 3, 4, 5, 6, 7, 8}));
#ifdef TLLIB_EVIDENCE_COMMIT
    tllib::test::emit_acceptance("AF13-T08", "m01_compatibility");
#endif
  } else if (name == "finite_join") {
    const SpaceSignature base{"space/A", "basis/1", "domain/A", "unit/1", "convention/A"};
    const std::array<int, 3> left{1, 2, 1};
    const std::array<int, 3> right{2, 1, 3};
    auto result = finite_join<int, int>(left, right, base, base,
                                        [](int a, int b) -> Result<bool> { return a == b; });
    const std::vector<std::pair<std::size_t, std::size_t>> expected{{0, 1}, {1, 0}, {2, 1}};
    assert(result && *result.value_if() == expected);
    auto refused = finite_join<int, int>(left, right, base, base, [](int a, int b) -> Result<bool> {
      if (a == 2)
        return invalid("Incompatible supplied base");
      return a == b;
    });
    assert(!refused && !refused.value_if());
    auto incompatible = base;
    incompatible.basis = "basis/2";
    int calls = 0;
    auto rejected =
        finite_join<int, int>({}, right, base, incompatible, [&](int, int) -> Result<bool> {
          ++calls;
          return true;
        });
    assert(!rejected && calls == 0);
#ifdef TLLIB_EVIDENCE_COMMIT
    tllib::test::emit_acceptance("AF12-T06", "m01_finite_join");
#endif
  } else if (name == "time") {
    const TimePoint m1{{TimeKind::monotonic, "clock-A/tick"}, 10},
        m2{{TimeKind::monotonic, "clock-A/tick"}, 20}, c1{{TimeKind::civil, "UTC/second"}, 100},
        c2{{TimeKind::civil, "UTC/second"}, 90};
    assert(*compare_time(m1, m2).value_if() == std::strong_ordering::less);
    assert(*compare_time(c1, c2).value_if() == std::strong_ordering::greater);
    assert(!compare_time(m1, c1));
    assert(!compare_time(m1, TimePoint{{TimeKind::monotonic, "clock-B/tick"}, 10}));
    assert(!compare_time(m1, TimePoint{{TimeKind::scientific, "clock-A/tick"}, 10}));
    assert(!compare_time(m1, TimePoint{{TimeKind::simulation, "clock-A/tick"}, 10}));
    assert(!compare_time(TimePoint{{TimeKind::civil, ""}, 0}, TimePoint{{TimeKind::civil, ""}, 0}));
    assert(validate_interval({m1, m2}));
    assert(!validate_interval({m2, m1}));
    assert(!validate_interval({m1, c1}));
  } else if (name == "precedence") {
    using Edge = PrecedenceOrder::Edge;
    auto result = PrecedenceOrder::create(4, std::array<Edge, 2>{{{0, 1}, {1, 2}}});
    assert(result);
    auto order = std::move(result).take_value();
    auto check = [&] {
      assert(*order.compare(0, 2).value_if() == Precedence::before);
      assert(*order.compare(2, 0).value_if() == Precedence::after);
      assert(*order.compare(0, 3).value_if() == Precedence::incomparable);
      assert(*order.compare(3, 3).value_if() == Precedence::same);
      assert(!order.compare(0, 4));
    };
    std::thread reader(check);
    check();
    reader.join();
    assert(!PrecedenceOrder::create(2, std::array<Edge, 2>{{{0, 1}, {1, 0}}}));
    assert(!PrecedenceOrder::create(2, std::array<Edge, 1>{{{0, 2}}}));
    // Exhaustive DAGs on four topologically ordered vertices (64 graphs).
    const std::array<Edge, 6> candidates{{{0, 1}, {0, 2}, {0, 3}, {1, 2}, {1, 3}, {2, 3}}};
    for (unsigned mask = 0; mask < 64; ++mask) {
      std::vector<Edge> edges;
      bool closure[4][4]{};
      for (std::size_t i = 0; i < candidates.size(); ++i) {
        if ((mask & (1u << i)) == 0)
          continue;
        auto [from, to] = candidates[i];
        edges.push_back({from, to});
        closure[from][to] = true;
      }
      for (std::size_t k = 0; k < 4; ++k)
        for (std::size_t i = 0; i < 4; ++i)
          for (std::size_t j = 0; j < 4; ++j)
            closure[i][j] = closure[i][j] || (closure[i][k] && closure[k][j]);
      auto graph = PrecedenceOrder::create(4, edges);
      assert(graph);
      for (std::size_t i = 0; i < 4; ++i)
        for (std::size_t j = 0; j < 4; ++j) {
          auto expected = i == j          ? Precedence::same
                          : closure[i][j] ? Precedence::before
                          : closure[j][i] ? Precedence::after
                                          : Precedence::incomparable;
          assert(*graph.value_if()->compare(i, j).value_if() == expected);
        }
    }
  } else
    return 2;
}
