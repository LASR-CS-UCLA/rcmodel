/******************************************************************************
*Name: Matthew Schnaider
*Assn: 5
*Prob: 1
*Date: November 5, 1998
*File: doublelist.h
*Dscp: Doubly-Linked List Header File
******************************************************************************/

#ifndef DOUBLELIST_TEMPLATE
#define DOUBLELIST_TEMPLATE

#include "abstractlist.h"
#include "node.h"
#include <stdlib.h>


template <class TYPE> class DoubleList : public AbstractList <TYPE> {
 public:
  
  DoubleList();                   //Null Constructor
  ~DoubleList();                   //Destructor
      
  bool isEmpty() const;           //
  void makeEmpty ();              //
  int count() const;              //Returns the number of elements on the 
	                                   //list
  void pushHead(TYPE& object);    //Puts an element at the Head of the list
  TYPE popHead();                 //Get an element at the Head of the list
	                                   //and remove it from the list 
  const TYPE& peekHead() const;   //Look at an element at the Head of the
                                 	  //list, but leave it there.

  void pushTail(TYPE& object);    //Puts an element at the Tail of the list
  TYPE popTail();                 //Get an element from the Tail of the
	                                   //list and remove it.
  const TYPE& peekTail() const;   //Look at an element at the Tail of the
                                 	  //list, but leave it there.

  TYPE removeObject(const TYPE& prototype);
  bool hasMember(const TYPE& prototype) const;

  void walkInit();
  TYPE walk();

 private:

  Node<TYPE>* Head;               //Points to the Head of a list
  Node<TYPE>* Tail;               //Points to the Tail of a list
  int counter;                    //keeps the count of elements on a list

  Node<TYPE>* Where;
};

#include "doublelist.icc"

#endif//DOUBLELIST_TEMPLATE
