//-*- mode: C++ -*- ------------------------------------------------------
// Red-black tree header
//
// $Id: redblack.h,v 1.3 2003/08/27 01:12:34 matt Exp $
//------------------------------------------------------------------------
/*!
  \file   include/redblack.h
  \author Scott Michel <scottm@cs.ucla.edu>
  \date   Sat Sep  1 17:15:26 2001
  \ingroup core_func
  
  \brief  Red-black tree template header file
  
Red-black trees have very nice performance characteristics, such as
O(lg n) insertion, traversal, and deletion. They are used in various
places inside of FLAPPS, from keeping track of reference counted
pointers to managing the hierarchy of names in the FLAPPS routing and
forwarding tables. This header file defines a template class that
implements red-black tree algorithms in Cormen, Leiserson and Rivest,
"Introduction to Algorithms".

Note: I liked the sentinel idea from the GNU redblack library and
borrowed it. It's a very cool idea.
*/

#ifndef red_black_tree_h

//! RedBlackTree lookup modes
/*!
  \ingroup core_func
*/
enum RBLookupMode { 
  //! Only one exact match
  EQUAL,
  //! Exact match or greater
  GTEQ,
  //! Exact match or less
  LTEQ,
  //! Less than
  LESS,
  //! Greater than key 
  GREATER
};

//! Internal tree node representation
template<typename T>
struct rbnode
{
  //! Internal node coloring (hence the name "red-black")
  enum nodecolor {
    BLACK,
    RED
  };
  //! Left branch
  rbnode<T> *left_;
  //! Right branch
  rbnode<T> *right_;
  //! Parent
  rbnode<T> *parent_;
  //! Current node color
  enum nodecolor color_;
  //! Pointer to data
  T* dataptr_;
#ifndef SWIG
  //! Sentinel node
  /*!

  The sentinel node is used to check for null values, such as an empty
  tree or determining when a node is a leaf, since a leaf's left_ and
  right_ subtrees will point to the sentinel.
  */
  static rbnode<T> sentinel;
#endif
#ifndef SWIG
  //! Default constructor
  inline rbnode() :
    left_(NULL), right_(NULL), parent_(NULL), color_(BLACK), dataptr_(NULL)
  { };
  //! Preferred constructor, initializes all members
  inline rbnode(rbnode<T> *left, rbnode<T> *right, rbnode<T> *up,
		nodecolor color, T *key) :
    left_(left), right_(right), parent_(up), color_(color), dataptr_(key)
  { }
  //! Copy constructor
  rbnode(const rbnode &src);
#endif
#ifdef SWIG
%rename(is_null) null;
#endif
  //! Test if the node is null (points to the sentinel)
  inline const bool null() const;
  //! Return the left branch of this node
  inline rbnode<T> *left() const
  { return left_; }
  //! Attach the left branch to new node
  inline void left(rbnode<T> *node)
  { left_ = node; }
  //! Return the right branch of this node
  inline rbnode<T> *right() const
  { return right_; }
  //! Test if left branch is empty
  inline const bool left_empty() const
  { return left_->null(); }
  //! Attach the right branch to a new node
  inline void right(rbnode<T> *node)
  { right_ = node; }
  //! Test if right branch is empty
  inline const bool right_empty() const
  { return right_->null(); }
  //! Return parent of this node
  inline rbnode<T> *parent() const
  { return parent_; }
  //! Attach new parent to this node
  inline void parent(rbnode<T> *node)
  { parent_ = node; }
  //! Test if parent is empty
  inline const bool parent_empty() const
  { return parent_->null(); }
  //! Grandparent of this node
  inline rbnode<T> *grandparent() const
  { return parent_->parent(); }
  //! Get the node's value (data pointer)
  inline T *value() const
  { return dataptr_; }
  //! Get successor to this rbnode<T> (for iteration)
  rbnode<T> *successor() const;
  //! Get predecessor to this node (for iteration)
  rbnode<T> *predecessor() const;
};

//------------------------------------------------------------------------
//! Red-black tree template class
/*!
  \ingroup core_func

  This class (quite obviously from the name) implements a red-black
  tree data structure. This tree stores pointers to objects of type T
  using a compare_func comparison class to order the insertion of data
  objects. An example of how the class is used can be found in the
  rbtest.cc test harness.

  \par

  The comparison class only needs to implement the operator(). The
  operator() takes two constant pointer arguments, lhs and rhs, and
  returns an integer. Returning <0 indicates that lhs is less than
  rhs, ==0 indicates lhs is equal to rhs, and >0 indicates that lhs is
  greater than rhs. An example for integers used in the test harness
  is:

  \code
  struct compare_class {
    int operator()(const int *lhs, const int *rhs) const
    {
      return(*lhs - *rhs);
    }
  };
  \endcode
 */

template<class T, class compare_func>
class RedBlackTree
{
public:
  //! Shorthand for rbnode<T>
  /*!
    \ingroup core_func
   */
  typedef rbnode<T>	rbnode_t;

  //! Default constructor
  RedBlackTree();

  //! Destructor
  ~RedBlackTree();

  //! Copy constructor
  RedBlackTree(const RedBlackTree &src);

#ifndef SWIG
  //! Assignment operator
  RedBlackTree &operator=(const RedBlackTree &src);
#endif

#ifndef SWIG
  //! Find, but do not insert
  T *find(const T *key) const;
#endif

  //! Insert new key (if duplicate, not reinserted)
  T *insert(T *key);

  //! Get first (leftmost) tree node (for iteration)
  rbnode_t *first() const;

  //! Get the first (leftmost) key
  T *first_value();

  //! Get last (rightmost) tree node (for iteration)
  rbnode_t *last();

  //! Get last (rightmost) key
  T *last_value();

  //! Next node greater than input key
  rbnode_t *successor(rbnode_t *key) const;

  //! Previous node less than input key
  rbnode_t *predecessor(rbnode_t *key) const;

  //! Lookup and intitialize iteratation
  T *lookup(RBLookupMode mode, const T *key);

  //! Remote a key and its node from the tree
  T *remove(T *key);

  //! Destroy the entire tree
  void destroy();

  //! Count the number of elements in the tree
  const int count() const
  { return count_; }

  //! Empty tree predicate
  const bool empty() const
  { return (root_ == &rbnode<T>::sentinel); }

private:
  //! Number of elements stored in the tree
  /*!
    The count is incremented upon insertion, decremented upon removal.
   */
  int			count_;

  //! Comparison function object
  compare_func         *compare;

  //! Tree root
  rbnode_t	       *root_;

  //! Destroy the tree from a given node on down...
  void destroy(rbnode<T> *node);

  //! Traverse the tree looking for key, insert if necessary
  rbnode_t *traverse(bool insert, T *key);

  //! Traverse the tree looking for key, insert if necessary
  rbnode_t *const_traverse(const T *key) const;

  //! Internal node removal method
  void remove_internal(rbnode_t *z);

  //! Lookup function
  rbnode_t *lookup_internal(RBLookupMode mode, const T *key);

  //! Fix the tree's red/black properties after node removal
  void fix_properties(rbnode<T> *x);

  //! Tree left rotatation method
  void left_rotate(rbnode<T> *x);

  //! Tree right rotation method
  void right_rotate(rbnode<T> *y);
};

//------------------------------------------------------------------------
//! Sentinel node, used instead of NULL for empty conditions
/*!
  This macro exists for template expansion as well as a declaration of
  the sentinel node itself.
 */
#define REDBLACK_SENTINEL(TYPE) \
rbnode< TYPE > rbnode< TYPE >::sentinel(&sentinel, &sentinel, &sentinel, rbnode< TYPE >::BLACK, NULL);

//------------------------------------------------------------------------
//! Test a node for null
/*!
  Instead of using the pointer NULL value, the null test is whether the
  node points to the sentinel node.
 */

template<class T>
inline const bool
rbnode<T>::null() const
{
  return this == &sentinel;
}

//! Generate C++ template declaration for RedBlackTrees
#define REDBLACK_TEMPLATE_DECL(TYPE, CMP_FUNC) \
  template class rbnode< TYPE >; \
  template class RedBlackTree< TYPE, CMP_FUNC >;

//! Generate GNU C++ template expansion for RedBlackTrees
#define REDBLACK_TEMPLATE_HAIR(TYPE, CMP_FUNC) \
  REDBLACK_TEMPLATE_DECL(TYPE, CMP_FUNC); \
  REDBLACK_SENTINEL(TYPE);

//------------------------------------------------------------------------
//! Manifest constant to prevent multiple inclusion
#define red_black_tree_h
#endif
