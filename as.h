#ifndef AS_H
#define AS_H

#include <iostream>

#include "doublelist.h"
#include "prefix.h"

#define ASLIST_SIZE 65536

class Prefix;

class AS {
 public:
  AS();
  AS(int ASnumber);
  ~AS();

  void init();

  int displayASnumber();
  int displayASpeers();

  int addValidPeeringPoint(int outof, int into);
  bool isValidPeeringPoint(int outof, int into);

  bool isFiltered(Prefix* source, Prefix* destination, AS* prevHop);
  
  bool operator==(const AS& right) const;

  DoubleList<AS*>* ASpeers;
  bool isRouteViewsNeighbor;
  bool isAsipre;
  bool isDegreeOne;
  int vcDegree;

  Prefix* singlyHomedSrc;

  int** validPeeringPoints;
  int* numValidPeeringPoints;
  int* sizeValidPeeringPoints;

  unsigned int ASnumber;
  
 private:
  
};

#endif//AS_H
