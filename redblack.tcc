//-*- mode: C++ -*- ------------------------------------------------------
// redblack.tcc
//
// (c) 2000-2002 Scott Michel and The Aerospace Corporation
// All Rights Reserved.
//
// Licensing of this source code is not yet determined. Copying,
// publication, or redistribution in any form is strictly prohibited.
//
// $Id: redblack.tcc,v 1.1 2003/08/18 21:55:43 matt Exp $
//------------------------------------------------------------------------
/*!
  \file   include/redblack.tcc
  \author Scott Michel <scottm@cs.ucla.edu>
  \date   Wed Oct  3 10:34:29 2001
  \ingroup core_func
  
  \brief  RedBlackTree template code (not header definitions)
*/

#if !defined(flapps_redblack_tcc)
#include <assert.h>

//------------------------------------------------------------------------

template<class T>
rbnode<T>::rbnode(const rbnode<T> &src)
{
  if (!src.left_empty()) {
    left_ = _NEW rbnode(*src.left_);
    left_->parent(this);
  } else
    left_ = &sentinel;

  if (!src.right_empty()) {
    right_ = _NEW rbnode(*src.right_);
    right_->parent(this);
  } else
    right_ = &sentinel;

  // Check to make sure, although if we've recursed, then it will get
  // set when we pop off the stack frame, it will get reset. This
  // really ought to apply only to the root node.

  parent_ = &sentinel;
  color_ = src.color_;
  dataptr_ = src.dataptr_;
}

//------------------------------------------------------------------------

template<class T>
rbnode<T> *
rbnode<T>::successor() const
{
  rbnode<T> *y;

  if (!right_empty()) {
    /* If right is not NULL then go right one and
    ** then keep going left until we find a node with
    ** no left pointer.
    */
    for (y = right(); !y->left_empty(); y=y->left());
  } else {
    /* Go up the tree until we get to a node that is on the
    ** left of its parent (or the root) and then return the
    ** parent.
    */

    const rbnode<T> *x = this;

    for (y = parent(); !y->null() && x == y->right(); /* empty */) {
      x = y;
      y = y->parent();
    }
  }

  return y;
}

//------------------------------------------------------------------------
/*!
  Return a pointer to the smallest key greater than x
 */

template<class T, class compare_func>
typename RedBlackTree<T, compare_func>::rbnode_t *
RedBlackTree<T, compare_func>::successor(rbnode_t *x) const
{
  rbnode<T>    *retval = x->successor();

  return (!retval->null() ? retval : NULL);
}

//------------------------------------------------------------------------

template<class T>
rbnode<T> *
rbnode<T>::predecessor() const
{
  rbnode<T> *y;

  if (!left_empty()) {
    /* If left is not NULL then go left one and then keep going right
     until we find a node with no right pointer. */
    for (y = left(); !y->right_empty(); y = y->right());
  } else {
    /* Go up the tree until we get to a node that is on the right of its
    parent (or the root) and then return the parent. */

    const rbnode<T>  *x = this;
    for (y = parent(); !y->null() && x == y->left(); /* empty */) {
      x = y;
      y = y->parent();
    }
  }

  return y;
}

//------------------------------------------------------------------------

template<class T, class compare_func>
typename RedBlackTree<T, compare_func>::rbnode_t *
RedBlackTree<T, compare_func>::predecessor(rbnode_t *x) const
{
  rbnode<T>    *retval = x->predecessor();

  return (!retval->null() ? retval : NULL);
}

//------------------------------------------------------------------------

template<class T, class compare_func>
RedBlackTree<T, compare_func>::RedBlackTree() :
  root_(&rbnode<T>::sentinel)
{
}

//------------------------------------------------------------------------
	
template<class T, class compare_func>
RedBlackTree<T, compare_func>::~RedBlackTree()
{
  destroy();
}

//------------------------------------------------------------------------

template<class T, class compare_func>
RedBlackTree<T, compare_func>::RedBlackTree(const RedBlackTree &src)
{
  // If the tree is null, keep it that way

  if (src.root_ != &rbnode_t::sentinel)
    root_ = _NEW rbnode_t(*src.root_);
  else
    root_ = &rbnode_t::sentinel;
}

//------------------------------------------------------------------------

template<class T, class compare_func>
RedBlackTree<T, compare_func> &
RedBlackTree<T, compare_func>::operator=(const RedBlackTree &rhs)
{
  if (this != &rhs) {
    // nuke existing tree, if necessary
    destroy();
    // Pretend we're just like the copy constructor

    // If the tree is empty, leave it that way.
    if (!rhs.root_->null())
      root_ = _NEW rbnode_t(*rhs.root_);
    else
      root_ = &rbnode_t::sentinel;
  }

  return *this;
}

//------------------------------------------------------------------------

template<class T, class compare_func>
void
RedBlackTree<T, compare_func>::destroy()
{
  destroy(root_);
  root_ = &rbnode<T>::sentinel;
}

//------------------------------------------------------------------------
/*!

  This function will blithely walk the tree and delete everything in
  sight.
*/

template<class T, class compare_func>
void
RedBlackTree<T, compare_func>::destroy(rbnode<T> *node)
{
  if (!node->null()) {
    if (!node->left_empty()) {
      destroy(node->left());
      node->left(&rbnode<T>::sentinel);
    }

    if (!node->right_empty()) {
      destroy(node->right());
      node->right(&rbnode<T>::sentinel);
    }

    delete node;
  }
}

//------------------------------------------------------------------------

template<class T, class compare_func>
T *
RedBlackTree<T, compare_func>::
remove(T *key)
{
  rbnode_t *x;
  T *y;

  if ((x = traverse(false, key))->null())
    return NULL;

  y = x->dataptr_;
  remove_internal(x);
  return(y);
}

//------------------------------------------------------------------------

template<class T, class compare_func>
rbnode<T> *
RedBlackTree<T, compare_func>::traverse(bool insert, T *key)
{
  rbnode_t *x,*y,*z;
  int cmp;
  bool found = false;

  y = &rbnode<T>::sentinel; /* points to the parent of x */
  x = root_;

  /* walk x down the tree */
  while (!x->null() && found == false) {
    y = x;
    assert(x->dataptr_ != (T *) NULL);
    cmp = compare_func()(key, x->dataptr_);
    if (cmp < 0)
      x = x->left();
    else if (cmp > 0)
      x=x->right();
    else
      found = true;
  }

  if (found || insert == false)
    return(x);

  z = new rbnode_t(&rbnode<T>::sentinel, &rbnode<T>::sentinel, y,
		   rbnode<T>::RED, key);

  if (y->null()) {
    root_ = z;
  } else {
    assert(z->dataptr_ != (T *) NULL);
    assert(y->dataptr_ != (T *) NULL);
    if (compare_func()(z->dataptr_, y->dataptr_) < 0)
      y->left(z);
    else
      y->right(z);
  }

  /* Having added a red node, we must now walk back up the tree balancing
   * it, by a series of rotations and changing of colours
   */

  x = z;

  /* While we are not at the top and our parent node is red
   * N.B. Since the root node is garanteed black, then we
   * are also going to stop if we are the child of the root
   */

  while (x != root_ && (x->parent()->color_ == rbnode<T>::RED)) {
    /* if our parent is on the left side of our grandparent */
    if (x->parent() == x->grandparent()->left()) {
      /* get the right side of our grandparent (uncle?) */
      y=x->grandparent()->right();
      if (y->color_ == rbnode<T>::RED) {
	/* make our parent black */
	x->parent()->color_ = rbnode<T>::BLACK;
	/* make our uncle black */
	y->color_ = rbnode<T>::BLACK;
	/* make our grandparent red */
	x->grandparent()->color_ = rbnode<T>::RED;
	/* now consider our grandparent */
	x = x->grandparent();
      } else {
	/* if we are on the right side of our parent */
	if (x == x->parent()->right()) {
	  /* Move up to our parent */
	  x=x->parent();
	  left_rotate(x);
	}

	/* make our parent black */
	x->parent()->color_ = rbnode<T>::BLACK;
	/* make our grandparent red */
	x->grandparent()->color_ = rbnode<T>::RED;
	/* right rotate our grandparent */
	right_rotate(x->grandparent());
      }
    } else {
      /* everything here is the same as above, but
       * exchanging left for right
       */

      y = x->grandparent()->left();
      if (y->color_ == rbnode<T>::RED) {
	x->parent()->color_ = rbnode<T>::BLACK;
	y->color_ = rbnode<T>::BLACK;
	x->grandparent()->color_ = rbnode<T>::RED;
	
	x=x->grandparent();
      } else {
	if (x == x->parent()->left()) {
	  x = x->parent();
	  right_rotate(x);
	}

	x->parent()->color_ = rbnode<T>::BLACK;
	x->grandparent()->color_ = rbnode<T>::RED;
	left_rotate(x->grandparent());
      }
    }
  }

  /* Set the root node black */
  root_->color_ = rbnode<T>::BLACK;
  return(z);
}

//------------------------------------------------------------------------

template<class T, class compare_func>
rbnode<T> *
RedBlackTree<T, compare_func>::const_traverse(const T *key) const
{
  rbnode_t *x;
  int cmp;

  x = root_;

  /* walk x down the tree */
  while (!x->null()) {
    assert(x->dataptr_ != (T *) NULL);
    cmp = compare_func()(key, x->dataptr_);
    if (cmp < 0)
      x = x->left();
    else if (cmp > 0)
      x = x->right();
    else
      return x;			// found it!
  }

  return &rbnode<T>::sentinel;
}

//------------------------------------------------------------------------

template<class T, class compare_func>
void
RedBlackTree<T, compare_func>::remove_internal(rbnode_t *z)
{
  rbnode_t *x, *y;

  y = (z->left_empty() || z->right_empty()) ? z : z->successor();

  if (!y->left_empty())
    x = y->left();
  else
    x = y->right();

  x->parent(y->parent());

  if (y->parent_empty())
    root_ = x;
  else {
    if (y == y->parent()->left())
      y->parent()->left(x);
    else
      y->parent()->right(x);
  }

  if (y != z) {
    z->dataptr_ = y->dataptr_;
  }

  if (y->color_ == rbnode<T>::BLACK)
   fix_properties(x);

  delete y;
}

//------------------------------------------------------------------------

/* Restore the reb-black properties after a delete */
template<class T, class compare_func>
void
RedBlackTree<T, compare_func>::fix_properties(rbnode<T> *x)
{
  rbnode_t     *w;

  while (x != root_ && x->color_ == rbnode<T>::BLACK) {
    if (x == x->parent()->left()) {
      w = x->parent()->right();
      if (w->color_ == rbnode<T>::RED) {
	w->color_ = rbnode<T>::BLACK;
	x->parent()->color_ = rbnode<T>::RED;
	left_rotate(x->parent());
	w=x->parent()->right();
      }
      
      if (w->left()->color_== rbnode<T>::BLACK
	  && w->right()->color_== rbnode<T>::BLACK) {
	w->color_ = rbnode<T>::RED;
	x=x->parent();
      } else {
	if (w->right()->color_ == rbnode<T>::BLACK) {
	  w->left()->color_= rbnode<T>::BLACK;
	  w->color_=rbnode<T>::RED;
	  right_rotate(w);
	  w=x->parent()->right();
	}


	w->color_=x->parent()->color_;
	x->parent()->color_ = rbnode<T>::BLACK;
	w->right()->color_ = rbnode<T>::BLACK;
	left_rotate(x->parent());
	x = root_;
      }
    } else {
      w=x->parent()->left();
      if (w->color_==rbnode<T>::RED) {
	w->color_= rbnode<T>::BLACK;
	x->parent()->color_=rbnode<T>::RED;
	right_rotate(x->parent());
	w=x->parent()->left();
      }

      if (w->right()->color_== rbnode<T>::BLACK
	  && w->left()->color_ == rbnode<T>::BLACK) {
	w->color_=rbnode<T>::RED;
	x=x->parent();
      } else {
	if (w->left()->color_ == rbnode<T>::BLACK) {
	  w->right()->color_= rbnode<T>::BLACK;
	  w->color_ = rbnode<T>::RED;
	  left_rotate(w);
	  w=x->parent()->left();
	}

	w->color_=x->parent()->color_;
	x->parent()->color_ = rbnode<T>::BLACK;
	w->left()->color_ = rbnode<T>::BLACK;
	right_rotate(x->parent());
	x = root_;
      }
    }
  }

  x->color_= rbnode<T>::BLACK;
}

//------------------------------------------------------------------------

template<class T, class compare_func>
void
RedBlackTree<T, compare_func>::left_rotate(rbnode<T> *x)
{
  rbnode_t *y;

  y = x->right(); /* set Y */

  /* Turn Y's left_ subtree into X's right subtree (move B)*/
  x->right(y->left());

  /* If B is not null, set it's parent to be X */
  if (!y->left_empty())
    y->left()->parent(x);

  /* Set Y's parent to be what X's parent was */
  y->parent(x->parent());

  /* if X was the root */
  if (x->parent_empty()) {
      root_ = y;
  } else {
    /* Set X's parent's left_ or right pointer to be Y */
    if (x == x->parent()->left()) {
      x->parent()->left(y);
    } else {
      x->parent()->right(y);
    }
  }

  /* Put X on Y's left */
  y->left(x);

  /* Set X's parent to be Y */
  x->parent(y);
}

//------------------------------------------------------------------------

template<class T, class compare_func>
void
RedBlackTree<T, compare_func>::right_rotate(rbnode<T> *y)
{
  rbnode_t *x;

  x=y->left(); /* set X */

  /* Turn X's right subtree into Y's left subtree (move B) */
  y->left(x->right());

  /* If B is not null, set it's parent to be Y */
  if (!x->right_empty())
    x->right()->parent(y);

  /* Set X's parent to be what Y's parent was */
  x->parent(y->parent());

  /* if Y was the root */
  if (y->parent_empty()) {
    root_ = x;
  } else {
    /* Set Y's parent's left or right pointer to be X */
    if (y == y->parent()->left()) {
      y->parent()->left(x);
    } else {
      y->parent()->right(x);
    }
  }

  /* Put Y on X's right */
  x->right(y);

  /* Set Y's parent to be X */
  y->parent(x);
}

//------------------------------------------------------------------------

template<class T, class compare_func>
T *
RedBlackTree<T, compare_func>::insert(T *key)
{
  rbnode_t     *x = traverse(true, key);
  return((x->null()) ? NULL : x->dataptr_);
}

//------------------------------------------------------------------------

template<class T, class compare_func>
T *
RedBlackTree<T, compare_func>::find(const T *key) const
{
  /* If we have a NULL root (empty tree) then just return */
  if (root_->null())
    return(NULL);

  rbnode_t *x = const_traverse(key);
  return((x->null()) ? NULL : x->dataptr_);
}

//------------------------------------------------------------------------

template<class T, class compare_func>
T *
RedBlackTree<T, compare_func>::lookup(RBLookupMode mode, const T *key)
{
  rbnode_t     *x= lookup_internal(mode, key);
  return((x->null()) ? NULL : x->dataptr_);
}

//------------------------------------------------------------------------

template<class T, class compare_func>
rbnode<T> *
RedBlackTree<T, compare_func>::first() const
{
  rbnode_t *x = root_, *y = &rbnode<T>::sentinel;

  /* Keep going left until we hit a NULL */
  while(!x->null()) {
    y=x;
    x=x->left();
  }

  return (!y->null() ? y : NULL);
}

//------------------------------------------------------------------------


template<class T, class compare_func>
T *
RedBlackTree<T, compare_func>::first_value()
{
  rbnode_t 	*retval = first();

  return (retval != NULL ? retval->value() : NULL);
}

//------------------------------------------------------------------------

template<class T, class compare_func>
rbnode<T> *
RedBlackTree<T, compare_func>::last()
{
  rbnode_t *x = root_, *y = &rbnode<T>::sentinel;

  /* Keep going right until we hit a NULL */
  while(!x->null()) {
    y=x;
    x=x->right();
  }

  return(!y->null() ? y : NULL);
}

//------------------------------------------------------------------------

template<class T, class compare_func>
T *
RedBlackTree<T, compare_func>::last_value()
{
  rbnode_t     *retval = last();

  return (retval != NULL ? retval->value() : NULL);
}

/* --------------------------------------------------------------------- */
/* Search for a key according to mode (see redblack.h)
*/

template<class T, class compare_func>
rbnode<T> *
RedBlackTree<T, compare_func>::lookup_internal(RBLookupMode mode,
					       const T *key)
{
  rbnode_t *x,*y;
  int cmp = 0;
  bool found = false;

  y = &rbnode<T>::sentinel; /* points to the parent of x */
  x = root_;

  /* walk x down the tree */
  while(!x->null() && found == false) {
    y=x;
    cmp = compare_func()(key, x->dataptr_);
    if (cmp < 0)
      x=x->left();
    else if (cmp > 0)
      x=x->right();
    else
      found = true;
  }

  if (found && (mode==EQUAL || mode==GTEQ || mode==LTEQ))
    return(x);
	
  if (!found && mode==EQUAL)
    return(&rbnode<T>::sentinel);
	
  if (mode==GTEQ || (!found && mode==GREATER)) {
    if (cmp > 0)
      return(y->successor());
    else
      return(y);
  }

  if (mode==LTEQ || (!found && mode==LESS)) {
    if (cmp < 0)
      return(y->predecessor());
    else
      return(y);
  }

  if (found && mode==GREATER)
    return(x->successor());

  if (found && mode==LESS)
    return(x->predecessor());
	
  /* Shouldn't get here */
  return(&rbnode<T>::sentinel);
}

//------------------------------------------------------------------------

template<class T, class compare_func>
const int
RedBlackTree<T, compare_func>::count()
{
  rbnode_t     *x = root_, *y = &rbnode<T>::sentinel;
  int		cnt = 0;

  /* Keep going left until we hit a NULL */
  while(!x->null()) {
    y = x;
    x = x->left();
  }

  for (x = y; !x->null(); cnt++, x = x->successor());
  return cnt;
}

//------------------------------------------------------------------------

/*! \example rbtest.cxx
 This is a test harness for the RedBlackTree template class.
*/

//------------------------------------------------------------------------
//! Manifest constant to prevent multiple headef file inclusion
#define flapps_redblack_tcc
#endif
