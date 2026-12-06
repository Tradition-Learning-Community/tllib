#include <tllib/providers/provider.hpp>

namespace tllib::providers {

core::Result<ProviderResponse> invoke_registered(const ProviderRegistry& registry,
                                                 const ProviderRequest& request,
                                                 const core::Version& expected_interface,
                                                 const runtime::ExecutionContext& context) {
  return registry.invoke(request, expected_interface, context);
}

} // namespace tllib::providers
