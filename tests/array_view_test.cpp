#include <array>
#include <cassert>
#include <cstddef>
#include <cstring>
#include <limits>
#include <tllib/core/array_view.hpp>
using tllib::core::ArrayView;
using tllib::core::DType;
using tllib::core::Layout;
int main(){
  std::array<double,6> matrix{};
  std::span<std::byte> bytes{reinterpret_cast<std::byte*>(matrix.data()),sizeof(matrix)};
  const std::array<std::size_t,2> shape{2,3};
  const std::array<std::ptrdiff_t,2> row{24,8},column{8,16};
  auto a=ArrayView::create_mutable(bytes,0,DType::float64,shape,row);
  assert(a && a.value_if()->layout()==Layout::row_major && a.value_if()->writable());
  const std::array<std::size_t,2> idx{1,2};
  const auto off=a.value_if()->byte_offset(idx);
  assert(off && *off.value_if()==40);
  auto b=ArrayView::create(bytes,0,DType::float64,shape,column);
  assert(b && b.value_if()->layout()==Layout::column_major && !b.value_if()->mutable_data());
  assert(*b.value_if()->byte_offset(idx).value_if()==40);
  auto c=ArrayView::create_mutable(bytes,0,DType::float64,shape,column);
  assert(c && c.value_if()->writable());
  const std::array<std::ptrdiff_t,2> stride{8,8};
  assert(!ArrayView::create_mutable(bytes,0,DType::float64,shape,stride));
  assert(ArrayView::create(bytes,0,DType::float64,shape,stride));
  const std::array<std::ptrdiff_t,2> reverse{-24,-8};
  auto d=ArrayView::create(bytes,40,DType::float64,shape,reverse);
  assert(d && *d.value_if()->byte_offset(idx).value_if()==0);
  assert(d.value_if()->data() == bytes.data() + 40);
  assert(*d.value_if()->element_data(idx).value_if() == bytes.data());
  assert(!d.value_if()->mutable_element_data(idx));
  assert(*a.value_if()->mutable_element_data(idx).value_if() == bytes.data() + 40);
  assert(!ArrayView::create(bytes,0,DType::float64,shape,reverse));
  const std::array<std::size_t,2> badidx{2,0};
  assert(!a.value_if()->byte_offset(badidx));
  assert(!a.value_if()->element_data(badidx));
  const std::array<std::size_t,2> huge{std::numeric_limits<std::size_t>::max(),2};
  assert(!ArrayView::create(bytes,0,DType::float64,huge,row));
  assert(!ArrayView::create(bytes,0,static_cast<DType>(200),shape,row));
  const std::array<std::size_t,2> badshape{3,3};
  assert(!ArrayView::create(bytes,0,DType::float64,badshape,row));
  const std::array<std::size_t,1> one{6};
  const std::array<std::ptrdiff_t,1> step{8};
  assert(ArrayView::create(bytes,0,DType::float64,one,step));
  assert(!ArrayView::create(bytes,1,DType::float64,one,step));
  const std::array<std::size_t,1> empty{0};
  assert(ArrayView::create(bytes,0,DType::float64,empty,step));
  // Read-only striding requires the actual allocation extent, not shape alone.
  const std::array<std::size_t, 1> strided_shape{3};
  const std::array<std::ptrdiff_t, 1> strided_step{16};
  const std::array<std::size_t, 1> last{2};
  const auto strided = ArrayView::create(bytes, 0, DType::float64, strided_shape, strided_step);
  assert(strided && strided.value_if()->layout() == Layout::strided);
  assert(*strided.value_if()->byte_offset(last).value_if() == 32);
  // AF13-T24: read the actual borrowed storage, not only the descriptor.
  const auto view = *strided.value_if();
  assert(view.data() == bytes.data() && !view.writable());
  const auto read_last = [&] {
    double value = 0;
    const auto offset = view.byte_offset(last);
    assert(offset);
    std::memcpy(&value, view.data() + *offset.value_if(), sizeof(value));
    return value;
  };
  matrix[4] = 5.0;
  assert(read_last() == 5.0);
  matrix[4] = 17.0;
  assert(read_last() == 17.0);
  const auto read_only = view.mutable_data();
  assert(!read_only && read_only.error_if()->stable_code == "READ_ONLY_BUFFER");
  const auto short_buffer =
      ArrayView::create(bytes.first(32), 0, DType::float64, strided_shape, strided_step);
  assert(!short_buffer && short_buffer.error_if()->stable_code == "BUFFER_OUT_OF_RANGE");
  const auto writable_strided =
      ArrayView::create_mutable(bytes, 0, DType::float64, strided_shape, strided_step);
  assert(!writable_strided && writable_strided.error_if()->stable_code == "BUFFER_ALIASING");
  return 0;
}
