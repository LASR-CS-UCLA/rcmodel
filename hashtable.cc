/******************************************************************************
*Name: Matthew Schnaider
*Date: December 5, 1998
*File: hashtable.cc
*Dscp: Hash Table Source File
******************************************************************************/

#ifndef HASHTABLE_CC
#define HASHTABLE_CC
#include "hashtable.h"

const float MAX_LOAD = 1;

/******************************************************************************
*Null Constructor
******************************************************************************/

HashTable::HashTable()
  :hashSize(1),
   longest_coll_chain(0),
   collisions(0),
   expansions(0),
   entries(0),
   prime(3), 
   where(0){
  bucket = _NEW DoubleList<Prefix*>[hashSize];
}

/******************************************************************************
*Size Constructor
******************************************************************************/

HashTable::HashTable(int size)
  :hashSize(size),
   longest_coll_chain(0),
   collisions(0),
   expansions(0),
   entries(0),
   prime(3),
   where(0){
  bucket = _NEW DoubleList<Prefix*>[hashSize];
}

/******************************************************************************
*Destructor
******************************************************************************/

HashTable::~HashTable() {
  delete[] bucket; 
}   

/******************************************************************************
*Key Generator
******************************************************************************/

unsigned int HashTable::generate_key(Prefix* pref) {
  unsigned int key;                      //make a key
  char* nextChar;                         
  char* word;
  word = pref->toString();  
 
  key = *word;                           //cast the first cahr to unsigned int

  //Perform a cyclic left shift 5 and XOR the result with the next character

  for(nextChar = word+1; *nextChar != '\0'; nextChar++) {
    key = ((key << 5) | (key >> 27)) ^ (unsigned int)(*nextChar);
  }

  return (key %= hashSize);              //take the result mod tablesize as 
                                         //a "unique" key
} 

/******************************************************************************
*Insert
******************************************************************************/

void HashTable::insert(Prefix* word) {
  int key = generate_key(word);        //generate the key once
  
  bucket[key].pushHead(word);          //push the word into the proper bucket

  int count = bucket[key].count() - 1; //find one less than the items in there

  if(longest_coll_chain < count) {     //if this is bigger than lcc, 
    longest_coll_chain++;             //incrememt
  }

  if(count > 0) {                       //if it's bigger than 0
    collisions++;                     //we've had a collision, so increment
  }

  entries++;                           //increment entries
  
  load_factor = (float)entries / (float)hashSize;
	                                     //calculate a load factor
  if(load_factor >= MAX_LOAD) {        //if we're over max load factor
    resize(newSize());              //we'll resize and lett new size choose
  }
}   

/******************************************************************************
*Has Member
******************************************************************************/

bool HashTable::hasMember(Prefix* prototype) {
                                   //find the bucket, and check the stuff in it
  return bucket[generate_key(prototype)].hasMember(prototype);
}

/******************************************************************************
*Table Stats: print the out to cerr
******************************************************************************/

void HashTable::stats() {
  fprintf(stderr, "\nHash Table Stats:\n");
  fprintf(stderr, "Table Size: %d\n", hashSize);
  fprintf(stderr, "Total Entries: %d\n", entries);
  fprintf(stderr, "Longest Collision Chain: %d\n", longest_coll_chain);
  fprintf(stderr, "Insertion Collisions: %d\n", collisions);
  fprintf(stderr, "Table Expansions: %d\n", expansions);
  fprintf(stderr, "Load Factor: %f\n\n", load_factor);
}

/******************************************************************************
*Resize
******************************************************************************/

void HashTable::resize(int newSize) {
  DoubleList<Prefix*>* bucket_temp;           //make a temp bucket
  bucket_temp = bucket;                     //and assign the onld bucket to it

  int i = hashSize - 1;                     //save one less than hashsize
  hashSize = newSize;                       //so that we can replace it with
                                            //new size
  bucket = _NEW DoubleList<Prefix*>[newSize];  //reallocate the bucket

  longest_coll_chain = 0;                   //reset the stats
  collisions = 0;                           //
  expansions++;                             //(incrementing expansions)
  entries = 0;                              //
  load_factor = 0;                          //

  for(; i >= 0; i--) {                      //move the buckets
    while(!bucket_temp[i].isEmpty()) {
      insert(bucket_temp[i].popHead());
    }
  }
  delete[] bucket_temp;                     //delete the old bucket thing
}

/******************************************************************************
*Prime Seeder
******************************************************************************/

int HashTable::newSize() {
  int j = 0;
  unsigned int twoPower = 1;

  //for p, a prime > 2, find the next prime 
  for(prime +=2; j != 1; prime+=2) {
    for(j = prime/2; prime%j != 0; j--) {}
  }

  //give up because the left shift will kill
  //us if we're bigger than an unsigned int
  if(prime > 31) {
    fprintf(stderr, "Error: Integer table indexing exceeded.\nGiving up.\n");
    exit(-2);
  }

  //left shift two power to get a power of 2^p
  
  return (signed)(twoPower << (prime-=2)) - 1;
}

/******************************************************************************
*List Members
******************************************************************************/

int HashTable::listMembers() {
  int i=0, j=0, k=0;

  for(i=0; i < hashSize; ++i) {
    bucket[i].walkInit();
    for(j = bucket[i].count(); j > 0; --j) {
      printf("Key: %d contains %s\n", i, bucket[i].walk()->toString());
      ++k;
    }
  }
  
  if(entries == k) {
    fprintf(stderr, "Number of entires is consistent.\n");
  }
  else {
    fprintf(stderr, "Number of entries is INCONSISTENT: %d vs. %d\n",
            entries,  k);
  }

  return k;
}

/******************************************************************************
*Get Member
******************************************************************************/

Prefix* HashTable::getMember(Prefix* prototype) {
  int key = generate_key(prototype);
  Prefix* prefix;

  //  cerr << "Checking key: " << key << endl;

  if(bucket[key].isEmpty()) {
    // cerr << "Claiming key: " << key << " is empty" << endl;
    return NULL;
  }
  
  bucket[key].walkInit();
  
  while((prefix = bucket[key].walk())) {
    if(prefix != NULL && *prototype == *prefix) {
      /*cerr << "Matching: " << endl 
	<< "  Networks: " << prototype.network 
	<< " and " << prefix->network << endl 
	<< "  Lengths: " << (unsigned short)prototype.length 
	<< " and " << (unsigned short)prefix->length << endl;
	if(prefix->length == 0) {
	 cerr << "Fooooo!" << endl;
	}*/
      return prefix;
    }
  }
  //  cerr << "Giving Up." << endl;
  
  return prefix;
}

/******************************************************************************
* Walk Init
******************************************************************************/

void HashTable::walkInit() {
  where = 0;
  if(where >= hashSize) {
    bucket[where].walkInit();
  }
}

/******************************************************************************
* Walk
******************************************************************************/

Prefix* HashTable::walk() {
  if(where >= hashSize) {
    return NULL;
  }
  if(bucket[where].isEmpty()) {
    while(bucket[where].isEmpty()) {
      if(++where >= hashSize) {
	return NULL;
      }
    }
    bucket[where].walkInit();
  }
  if((temp = bucket[where].walk())) {
    return temp;
  }
  if(++where >= hashSize) {
    return NULL;
  }
  bucket[where].walkInit();
  return walk();
}


#endif//HASHTABLE_CC
