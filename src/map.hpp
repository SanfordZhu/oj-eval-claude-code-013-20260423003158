/**
* implement a container like std::map
*/
#ifndef SJTU_MAP_HPP
#define SJTU_MAP_HPP

// only for std::less<T>
#include <functional>
#include <cstddef>
#include "utility.hpp"
#include "exceptions.hpp"

namespace sjtu {

template<
   class Key,
   class T,
   class Compare = std::less <Key>
   > class map {
public:
   /**
  * the internal type of data.
  * it should have a default constructor, a copy constructor.
  * You can use sjtu::map as value_type by typedef.
    */
   typedef pair<const Key, T> value_type;

private:
   // Red-Black Tree node structure
   struct Node {
       value_type *data;
       Node *left;
       Node *right;
       Node *parent;
       bool color; // true for red, false for black

       Node(const value_type &val, Node *p = nullptr)
           : data(new value_type(val)), left(nullptr), right(nullptr), parent(p), color(true) {}

       // Constructor for nil node (without data)
       Node(Node *p = nullptr, bool is_nil = true)
           : data(nullptr), left(nullptr), right(nullptr), parent(p), color(false) {}

       ~Node() {
           if (data) delete data;
       }
   };

   Node *root;
   Node *nil; // Sentinel node
   size_t map_size;
   Compare comp;

   // Helper functions for Red-Black Tree
   void leftRotate(Node *x) {
       Node *y = x->right;
       x->right = y->left;
       if (y->left != nil) y->left->parent = x;
       y->parent = x->parent;
       if (x->parent == nil) root = y;
       else if (x == x->parent->left) x->parent->left = y;
       else x->parent->right = y;
       y->left = x;
       x->parent = y;
   }

   void rightRotate(Node *x) {
       Node *y = x->left;
       x->left = y->right;
       if (y->right != nil) y->right->parent = x;
       y->parent = x->parent;
       if (x->parent == nil) root = y;
       else if (x == x->parent->right) x->parent->right = y;
       else x->parent->left = y;
       y->right = x;
       x->parent = y;
   }

   void insertFixup(Node *z) {
       while (z->parent->color) { // while parent is red
           if (z->parent == z->parent->parent->left) {
               Node *y = z->parent->parent->right;
               if (y->color) { // case 1: uncle is red
                   z->parent->color = false;
                   y->color = false;
                   z->parent->parent->color = true;
                   z = z->parent->parent;
               } else {
                   if (z == z->parent->right) { // case 2: z is right child
                       z = z->parent;
                       leftRotate(z);
                   }
                   // case 3: z is left child
                   z->parent->color = false;
                   z->parent->parent->color = true;
                   rightRotate(z->parent->parent);
               }
           } else {
               Node *y = z->parent->parent->left;
               if (y->color) { // case 1: uncle is red
                   z->parent->color = false;
                   y->color = false;
                   z->parent->parent->color = true;
                   z = z->parent->parent;
               } else {
                   if (z == z->parent->left) { // case 2: z is left child
                       z = z->parent;
                       rightRotate(z);
                   }
                   // case 3: z is right child
                   z->parent->color = false;
                   z->parent->parent->color = true;
                   leftRotate(z->parent->parent);
               }
           }
       }
       root->color = false;
   }

   void transplant(Node *u, Node *v) {
       if (u->parent == nil) root = v;
       else if (u == u->parent->left) u->parent->left = v;
       else u->parent->right = v;
       v->parent = u->parent;
   }

   Node* minimum(Node *x) const {
       while (x->left != nil) x = x->left;
       return x;
   }

   Node* maximum(Node *x) const {
       while (x->right != nil) x = x->right;
       return x;
   }

   void eraseFixup(Node *x) {
       while (x != root && !x->color) {
           if (x == x->parent->left) {
               Node *w = x->parent->right;
               if (w->color) { // case 1: sibling is red
                   w->color = false;
                   x->parent->color = true;
                   leftRotate(x->parent);
                   w = x->parent->right;
               }
               if (!w->left->color && !w->right->color) { // case 2: both children black
                   w->color = true;
                   x = x->parent;
               } else {
                   if (!w->right->color) { // case 3: right child black
                       w->left->color = false;
                       w->color = true;
                       rightRotate(w);
                       w = x->parent->right;
                   }
                   // case 4
                   w->color = x->parent->color;
                   x->parent->color = false;
                   w->right->color = false;
                   leftRotate(x->parent);
                   x = root;
               }
           } else {
               Node *w = x->parent->left;
               if (w->color) { // case 1: sibling is red
                   w->color = false;
                   x->parent->color = true;
                   rightRotate(x->parent);
                   w = x->parent->left;
               }
               if (!w->right->color && !w->left->color) { // case 2: both children black
                   w->color = true;
                   x = x->parent;
               } else {
                   if (!w->left->color) { // case 3: left child black
                       w->right->color = false;
                       w->color = true;
                       leftRotate(w);
                       w = x->parent->left;
                   }
                   // case 4
                   w->color = x->parent->color;
                   x->parent->color = false;
                   w->left->color = false;
                   rightRotate(x->parent);
                   x = root;
               }
           }
       }
       x->color = false;
   }

   void destroy(Node *node) {
       if (node == nil) return;
       destroy(node->left);
       destroy(node->right);
       delete node;
   }

   Node* copy(Node *node, Node *parent) {
       // Check if node is nil by checking if data is nullptr
       if (node == nullptr || node->data == nullptr) return nil;
       Node *newNode = new Node(*(node->data), parent);
       newNode->color = node->color;
       newNode->left = copy(node->left, newNode);
       newNode->right = copy(node->right, newNode);
       return newNode;
   }

   Node* findNode(const Key &key) const {
       Node *current = root;
       while (current != nil) {
           if (comp(key, current->data->first)) current = current->left;
           else if (comp(current->data->first, key)) current = current->right;
           else return current;
       }
       return nil;
   }

public:
   /**
  * see BidirectionalIterator at CppReference for help.
  *
  * if there is anything wrong throw invalid_iterator.
  *     like it = map.begin(); --it;
  *       or it = map.end(); ++end();
    */
   class const_iterator;
   class iterator {
   private:
       Node *node;
       const map *container;

   public:
       iterator(Node *n = nullptr, const map *c = nullptr) : node(n), container(c) {}

       iterator(const iterator &other) : node(other.node), container(other.container) {}

       /**
    * TODO iter++
        */
       iterator operator++(int) {
           iterator temp = *this;
           ++(*this);
           return temp;
       }

       /**
    * TODO ++iter
        */
       iterator &operator++() {
           if (node == container->nil) throw invalid_iterator();
           if (node->right != container->nil) {
               node = node->right;
               while (node->left != container->nil) node = node->left;
           } else {
               Node *parent = node->parent;
               while (parent != container->nil && node == parent->right) {
                   node = parent;
                   parent = parent->parent;
               }
               node = parent;
           }
           return *this;
       }

       /**
    * TODO iter--
        */
       iterator operator--(int) {
           iterator temp = *this;
           --(*this);
           return temp;
       }

       /**
    * TODO --iter
        */
       iterator &operator--() {
           if (node == container->nil) {
               // end() iterator, go to last element
               if (container->root == container->nil) throw invalid_iterator();
               node = container->maximum(container->root);
           } else if (node->left != container->nil) {
               node = node->left;
               while (node->right != container->nil) node = node->right;
           } else {
               Node *parent = node->parent;
               while (parent != container->nil && node == parent->left) {
                   node = parent;
                   parent = parent->parent;
               }
               if (parent == container->nil) throw invalid_iterator();
               node = parent;
           }
           return *this;
       }

       /**
    * a operator to check whether two iterators are same (pointing to the same memory).
        */
       value_type &operator*() const {
           if (node == container->nil) throw invalid_iterator();
           return *(node->data);
       }

       bool operator==(const iterator &rhs) const {
           return node == rhs.node && container == rhs.container;
       }

       bool operator==(const const_iterator &rhs) const {
           return node == rhs.node && container == rhs.container;
       }

       /**
    * some other operator for iterator.
        */
       bool operator!=(const iterator &rhs) const {
           return !(*this == rhs);
       }

       bool operator!=(const const_iterator &rhs) const {
           return !(*this == rhs);
       }

       /**
    * for the support of it->first.
    * See <http://kelvinh.github.io/blog/2013/11/20/overloading-of-member-access-operator-dash-greater-than-symbol-in-cpp/> for help.
        */
       value_type *operator->() const noexcept {
           return &(*(node->data));
       }

       friend class map;
       friend class const_iterator;
   };

   class const_iterator {
   private:
       const Node *node;
       const map *container;

   public:
       const_iterator(const Node *n = nullptr, const map *c = nullptr) : node(n), container(c) {}

       const_iterator(const const_iterator &other) : node(other.node), container(other.container) {}

       const_iterator(const iterator &other) : node(other.node), container(other.container) {}

       const_iterator operator++(int) {
           const_iterator temp = *this;
           ++(*this);
           return temp;
       }

       const_iterator &operator++() {
           if (node == container->nil) throw invalid_iterator();
           if (node->right != container->nil) {
               node = node->right;
               while (node->left != container->nil) node = node->left;
           } else {
               const Node *parent = node->parent;
               while (parent != container->nil && node == parent->right) {
                   node = parent;
                   parent = parent->parent;
               }
               node = parent;
           }
           return *this;
       }

       const_iterator operator--(int) {
           const_iterator temp = *this;
           --(*this);
           return temp;
       }

       const_iterator &operator--() {
           if (node == container->nil) {
               if (container->root == container->nil) throw invalid_iterator();
               node = container->maximum(container->root);
           } else if (node->left != container->nil) {
               node = node->left;
               while (node->right != container->nil) node = node->right;
           } else {
               const Node *parent = node->parent;
               while (parent != container->nil && node == parent->left) {
                   node = parent;
                   parent = parent->parent;
               }
               if (parent == container->nil) throw invalid_iterator();
               node = parent;
           }
           return *this;
       }

       const value_type &operator*() const {
           if (node == container->nil) throw invalid_iterator();
           return *(node->data);
       }

       bool operator==(const iterator &rhs) const {
           return node == rhs.node && container == rhs.container;
       }

       bool operator==(const const_iterator &rhs) const {
           return node == rhs.node && container == rhs.container;
       }

       bool operator!=(const iterator &rhs) const {
           return !(*this == rhs);
       }

       bool operator!=(const const_iterator &rhs) const {
           return !(*this == rhs);
       }

       const value_type *operator->() const noexcept {
           return &(*(node->data));
       }

       friend class map;
   };


   /**
  * TODO two constructors
    */
   map() : map_size(0), comp() {
       // Create nil node using nil constructor
       nil = new Node(nullptr, true);
       nil->left = nil->right = nil->parent = nil;
       root = nil;
   }

   map(const map &other) : map_size(other.map_size), comp(other.comp) {
       // Create nil node using nil constructor
       nil = new Node(nullptr, true);
       nil->left = nil->right = nil->parent = nil;
       root = copy(other.root, nil);
   }

   /**
  * TODO assignment operator
    */
   map &operator=(const map &other) {
       if (this == &other) return *this;
       clear();
       delete nil;

       map_size = other.map_size;
       comp = other.comp;
       nil = new Node(nullptr, true);
       nil->left = nil->right = nil->parent = nil;
       root = copy(other.root, nil);
       return *this;
   }

   /**
  * TODO Destructors
    */
   ~map() {
       clear();
       delete nil;
   }

   /**
  * TODO
  * access specified element with bounds checking
  * Returns a reference to the mapped value of the element with key equivalent to key.
  * If no such element exists, an exception of type `index_out_of_bound'
    */
   T &at(const Key &key) {
       Node *node = findNode(key);
       if (node == nil) throw index_out_of_bound();
       return node->data->second;
   }

   const T &at(const Key &key) const {
       const Node *node = findNode(key);
       if (node == nil) throw index_out_of_bound();
       return node->data->second;
   }

   /**
  * TODO
  * access specified element
  * Returns a reference to the value that is mapped to a key equivalent to key,
  *   performing an insertion if such key does not already exist.
    */
   T &operator[](const Key &key) {
       Node *node = findNode(key);
       if (node != nil) return node->data->second;

       // Insert new node with value-initialized T
       value_type new_pair(key, T());
       auto result = insert(new_pair);
       return result.first.node->data->second;
   }

   /**
  * behave like at() throw index_out_of_bound if such key does not exist.
    */
   const T &operator[](const Key &key) const {
       return at(key);
   }

   /**
  * return a iterator to the beginning
    */
   iterator begin() {
       if (root == nil) return iterator(nil, this);
       return iterator(minimum(root), this);
   }

   const_iterator cbegin() const {
       if (root == nil) return const_iterator(nil, this);
       return const_iterator(minimum(root), this);
   }

   /**
  * return a iterator to the end
  * in fact, it returns past-the-end.
    */
   iterator end() {
       return iterator(nil, this);
   }

   const_iterator cend() const {
       return const_iterator(nil, this);
   }

   /**
  * checks whether the container is empty
  * return true if empty, otherwise false.
    */
   bool empty() const {
       return map_size == 0;
   }

   /**
  * returns the number of elements.
    */
   size_t size() const {
       return map_size;
   }

   /**
  * clears the contents
    */
   void clear() {
       destroy(root);
       root = nil;
       map_size = 0;
   }

   /**
  * insert an element.
  * return a pair, the first of the pair is
  *   the iterator to the new element (or the element that prevented the insertion),
  *   the second one is true if insert successfully, or false.
    */
   pair<iterator, bool> insert(const value_type &value) {
       Node *y = nil;
       Node *x = root;

       while (x != nil) {
           y = x;
           if (comp(value.first, x->data->first)) x = x->left;
           else if (comp(x->data->first, value.first)) x = x->right;
           else return pair<iterator, bool>(iterator(x, this), false);
       }

       Node *z = new Node(value, y);
       if (y == nil) root = z;
       else if (comp(value.first, y->data->first)) y->left = z;
       else y->right = z;

       z->left = z->right = nil;
       z->color = true;
       insertFixup(z);
       map_size++;
       return pair<iterator, bool>(iterator(z, this), true);
   }

   /**
  * erase the element at pos.
  *
  * throw if pos pointed to a bad element (pos == this->end() || pos points an element out of this)
    */
   void erase(iterator pos) {
       if (pos.container != this || pos.node == nil) throw invalid_iterator();

       Node *z = pos.node;
       Node *y = z;
       Node *x;
       bool y_original_color = y->color;

       if (z->left == nil) {
           x = z->right;
           transplant(z, z->right);
       } else if (z->right == nil) {
           x = z->left;
           transplant(z, z->left);
       } else {
           y = minimum(z->right);
           y_original_color = y->color;
           x = y->right;
           if (y->parent == z) {
               x->parent = y;
           } else {
               transplant(y, y->right);
               y->right = z->right;
               y->right->parent = y;
           }
           transplant(z, y);
           y->left = z->left;
           y->left->parent = y;
           y->color = z->color;
       }

       delete z;
       map_size--;

       if (!y_original_color) eraseFixup(x);
   }

   /**
  * Returns the number of elements with key
  *   that compares equivalent to the specified argument,
  *   which is either 1 or 0
  *     since this container does not allow duplicates.
  * The default method of check the equivalence is !(a < b || b > a)
    */
   size_t count(const Key &key) const {
       return findNode(key) != nil ? 1 : 0;
   }

   /**
  * Finds an element with key equivalent to key.
  * key value of the element to search for.
  * Iterator to an element with key equivalent to key.
  *   If no such element is found, past-the-end (see end()) iterator is returned.
    */
   iterator find(const Key &key) {
       Node *node = findNode(key);
       return iterator(node, this);
   }

   const_iterator find(const Key &key) const {
       const Node *node = findNode(key);
       return const_iterator(node, this);
   }
};

}

#endif