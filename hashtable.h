/******************************************************************************
*Name: Matthew Schnaider
*Date: December 5, 1998
*File: hashtable.hh
*Dscp: Hash Table Header File
******************************************************************************/

#ifndef HASHTABLE_HH
#define HASHTABLE_HH

#include <stdlib.h>
#include <iostream.h>
#include "doublelist.hh"
#include "prefix.h"

class Prefix;

class HashTable {
 public:
  HashTable();                   //Null Constructor
  HashTable(int size);           //Size Constructor
  ~HashTable();                   //Destructor
      
  unsigned int generate_key(Prefix* word); //generates nearly unique hash key
  void insert(Prefix* word);       //performs insertion and calls generatekey
  
  void resize(int newSize);      //resizes to an arbitrary size;
  void stats();                  //prints hash table stats to cerr
  int newSize();                 //default arg to resize

  bool hasMember(Prefix* prototype); //searches the hashtable for a string
  int listMembers();
  Prefix* getMember(Prefix* prototype);

  void walkInit();
  Prefix* walk();
  
 private:

  DoubleList<Prefix*>* bucket;         //Array of buckets
  int hashSize;                      //size of array
  int longest_coll_chain;            //hashtable stats
  int collisions;                    //"
  int expansions;                    //"
  int entries;                       //"
  float load_factor;                 //"
  int prime;                         //newsize seed

  int where;                         //keep track of where we are when walking
  Prefix* temp;                      //knapsack while we're walking
  
};

#endif//HASHTABLE_HH
