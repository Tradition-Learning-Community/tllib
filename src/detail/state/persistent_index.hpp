#pragma once
#include <algorithm>
#include <functional>
#include <memory>
#include <span>
#include <utility>

namespace tllib::detail::state {

// Private immutable AVL tree with path copying. Copying an index shares its root.
// Updates allocate only the search path and rotation nodes. No erase is needed:
// retired identities and historical revisions must remain addressable.
template <class Key, class Value> class PersistentIndex {
  struct Node;
  using Link = std::shared_ptr<const Node>;
  struct Node {
    Key key;
    Value value;
    Link left;
    Link right;
    int height;
  };

public:
  [[nodiscard]] bool empty() const noexcept {
    return !root_;
  }
  // Private bulk construction: keys must be valid, sorted and strictly unique.
  // The replacement root is published only after the complete tree is built.
  using SortedEntry = std::pair<const Key*, Value>;
  void assign_sorted_unique(std::span<const SortedEntry> entries) {
    root_ = build_sorted(entries);
  }
  [[nodiscard]] const Value* find(const Key& key) const {
    auto* node = root_.get();
    while (node) {
      if (std::less<Key>{}(key, node->key))
        node = node->left.get();
      else if (std::less<Key>{}(node->key, key))
        node = node->right.get();
      else
        return &node->value;
    }
    return nullptr;
  }

  // Strong exception guarantee: the old root stays intact until success.
  void insert_or_assign(const Key& key, const Value& value) {
    root_ = insert(root_, key, value);
  }

private:
  static int height(const Link& node) noexcept {
    return node ? node->height : 0;
  }
  static Link make(const Key& key, const Value& value, Link left, Link right) {
    const int depth = 1 + std::max(height(left), height(right));
    return std::make_shared<const Node>(Node{key, value, std::move(left), std::move(right), depth});
  }
  static Link build_sorted(std::span<const SortedEntry> entries) {
    if (entries.empty())
      return {};
    const auto middle = entries.size() / 2;
    auto left = build_sorted(entries.first(middle));
    auto right = build_sorted(entries.subspan(middle + 1));
    return make(*entries[middle].first, entries[middle].second, std::move(left), std::move(right));
  }
  static Link rotate_left(const Link& node) {
    const auto& right = node->right;
    auto left = make(node->key, node->value, node->left, right->left);
    return make(right->key, right->value, std::move(left), right->right);
  }
  static Link rotate_right(const Link& node) {
    const auto& left = node->left;
    auto right = make(node->key, node->value, left->right, node->right);
    return make(left->key, left->value, left->left, std::move(right));
  }
  static Link balance(Link node) {
    const int delta = height(node->left) - height(node->right);
    if (delta > 1) {
      if (height(node->left->right) > height(node->left->left))
        node = make(node->key, node->value, rotate_left(node->left), node->right);
      return rotate_right(node);
    }
    if (delta < -1) {
      if (height(node->right->left) > height(node->right->right))
        node = make(node->key, node->value, node->left, rotate_right(node->right));
      return rotate_left(node);
    }
    return node;
  }
  static Link insert(const Link& node, const Key& key, const Value& value) {
    if (!node)
      return make(key, value, {}, {});
    if (std::less<Key>{}(key, node->key))
      return balance(make(node->key, node->value, insert(node->left, key, value), node->right));
    if (std::less<Key>{}(node->key, key))
      return balance(make(node->key, node->value, node->left, insert(node->right, key, value)));
    return make(key, value, node->left, node->right);
  }

  Link root_;
};

} // namespace tllib::detail::state
