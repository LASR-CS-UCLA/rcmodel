#ifndef ABSTRACTLIST_H
#define ABSTRACTLIST_H

/*
 * Abstract interface for a list class.
 *
 * This interface is similar to that shown in Weiss, but uses somewhat
 * different coding standards and imposes different requirements on
 * the implementer of a specific list class.
 *
 * Requirements placed on the template data type:
 *
 *    - Must have a zero-parameter constructor
 *    - Must have a copy constructor (so that the pop routines can return
 *	by value)
 *    - Must support operator== (so that remove and hasMember can find
 *	the referenced member)
 *
 * The basic functionality provided in the abstract class allows
 * adding and removing elements at both the head and the tail of the
 * list, testing the number of elements on the list, peeking at the
 * head and tail of the list, emptying the list, removing a chosen
 * list member, and testing whether a chosen member is present.  The
 * precise interfaces for these functions are given below.
 */

template <class DATA_TYPE> class AbstractList
    {
    public:
			AbstractList();
					// Constructor for the list
	virtual		~AbstractList();
					// Destructor for abstract lists
	/*
	 * Functions for testing the list
	 */
	virtual bool	isEmpty() const = 0;
					// Test for an empty list
	virtual bool	isFull() const;
					// Test for a full list.  By default
					// ..it simply returns false
	virtual int	count() const = 0;
					// Return number of members in list
					// ..Note that isEmpty() is the same as
					// ..count() == 0
	/*
	 * Function for emptying the list.  This deletes anything that
	 * is currently on the list.
	 */
	virtual void	makeEmpty() = 0;
	/*
	 * Basic head/tail manipulation.  The push routines place a
	 * copy of an object at the head or tail of the list.  The pop
	 * routines remove an object from the head or tail of the list
	 * and return the removed object.  The peek routines return an
	 * object but do not remove it; for efficiency they return a
	 * reference and insist that the caller will not be allowed to
	 * change the object (const).
	 */
	virtual void	pushHead(DATA_TYPE& object) = 0;
					// Push an object at the front
					// ..of the list
	
	virtual void	pushTail(DATA_TYPE& object) = 0;
					// Push an object at the back
					// ..of the list
	
	virtual DATA_TYPE
			popHead() = 0;	// Remove and return first object
	virtual DATA_TYPE
			popTail() = 0;	// Remove and return last object
	virtual const DATA_TYPE&
			peekHead() const = 0;
					// Allow examination of first object
	virtual const DATA_TYPE&
			peekTail() const = 0;
					// Allow examination of last object
	/*
	 * Complex search/manipulation routines.  In each case, a
	 * prototype object is given.  The prototype is compared
	 * against members of the list, and the chosen operation is
	 * performed when the prototype is found, as follows:
	 *
	 * removeObject(prototype)
	 *	The first object matching the prototype is removed
	 *	from the list.  The removed object is returned as the
	 *	value of the function (note that, depending on the
	 *	definition of operator==, the returned object might
	 *	not be bit-for-bit identical with the prototype).
	 *	It is an error to attempt to remove an object that
	 *	does not exist.
	 * hasMember(prototype)
	 *	Returns true if the list contains an object that
	 *	matches the prototype.
	 */
	virtual DATA_TYPE
			removeObject(const DATA_TYPE& prototype) = 0;
					// Remove first match for prototype
	virtual bool	hasMember(const DATA_TYPE& prototype) const = 0;
					// Test whether an object is a member
    };

#include "abstractlist.icc"

#endif // ABSTRACTLIST_H

