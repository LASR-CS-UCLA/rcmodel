/******************************************************************************
*Name: Matthew Schnaider
*Assn: 5
*Prob: 1
*Date: November 5, 1998
*File: node.h
*Dscp: Doubly-Linked Node Header File
******************************************************************************/

#ifndef NODE_TEMPLATE
#define NODE_TEMPLATE


template <class TYPE> class Node
   {
   public:
	   Node(TYPE& object);  //Constructor

	   Node<TYPE>* Next;    //Pointer to next node in list
	   Node<TYPE>* Prev;    //Pointer to previous node in list
 	   TYPE Stuff;          //Copy of data element, aka "the Stuff"
   };

#include "node.icc"

#endif//NODE_TEMPLATE
