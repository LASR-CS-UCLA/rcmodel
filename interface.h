#ifndef INTERFACE_H
#define INTERFACE_H

#include "path.h"

class Interface {
 public:
  Interface();
  Interface(AS, AS);
  ~Interface();

  void setIface(AS from, AS to);
  int operator()(const Interface* lhs, const Interface* rhs) const;

  AS from;
  AS to;

  int refCount;

  unsigned int timestamp;
  bool purged;
};

#endif//INTERFACE_H
