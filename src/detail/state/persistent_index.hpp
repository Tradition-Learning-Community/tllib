#pragma once
#include <algorithm>
#include <functional>
#include <memory>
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
  // A transient builder for an empty index. It creates the very same AVL
  // topology as ordered persistent insertions, but mutates only its own
  // unpublished nodes. No mutable alias escapes finish().
  class InitialBuilder {
  public:
    InitialBuilder() = default;
    InitialBuilder(const InitialBuilder&) = delete;
    InitialBuilder& operator=(const InitialBuilder&) = delete;
    void insert_unique(const Key& key, const Value& value) {
      insert_initial(root_, key, value);
    }
    [[nodiscard]] PersistentIndex finish() && noexcept {
      PersistentIndex result;
      result.root_ = std::move(root_);
      return result;
    }

  private:
    Link root_;
  };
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
  // Only InitialBuilder calls these routines. Its nodes are constructed as
  // non-const objects and have no external owners until the root is moved to
  // the persistent index. Published nodes are never passed to these routines.
  static Node& mutable_initial(const Link& link) noexcept {
    return *const_cast<Node*>(link.get());
  }
  static void refresh(Node& node) noexcept {
    node.height = 1 + std::max(height(node.left), height(node.right));
  }
  static void rotate_initial_left(Link& root) noexcept {
    auto& node = mutable_initial(root);
    auto right = std::move(node.right);
    auto& pivot = mutable_initial(right);
    node.right = std::move(pivot.left);
    refresh(node);
    pivot.left = std::move(root);
    refresh(pivot);
    root = std::move(right);
  }
  static void rotate_initial_right(Link& root) noexcept {
    auto& node = mutable_initial(root);
    auto left = std::move(node.left);
    auto& pivot = mutable_initial(left);
    node.left = std::move(pivot.right);
    refresh(node);
    pivot.right = std::move(root);
    refresh(pivot);
    root = std::move(left);
  }
  static void insert_initial(Link& root, const Key& key, const Value& value) {
    if (!root) {
      root = std::make_shared<Node>(Node{key, value, {}, {}, 1});
      return;
    }
    auto& node = mutable_initial(root);
    if (std::less<Key>{}(key, node.key))
      insert_initial(node.left, key, value);
    else if (std::less<Key>{}(node.key, key))
      insert_initial(node.right, key, value);
    else {
      // The caller validates uniqueness before building. Retain assignment
      // semantics even if a private future caller supplies a repeated key.
      node.value = value;
      return;
    }
    refresh(node);
    const int delta = height(node.left) - height(node.right);
    if (delta > 1) {
      if (height(node.left->right) > height(node.left->left))
        rotate_initial_left(node.left);
      rotate_initial_right(root);
    } else if (delta < -1) {
      if (height(node.right->left) > height(node.right->right))
        rotate_initial_right(node.right);
      rotate_initial_left(root);
    }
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
