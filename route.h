#ifndef ROUTE_H
#define ROUTE_H

#include "path.h"
#include "prefix.h"

class Prefix;

class Route {
 public:
  Route();
  Route(Prefix* prefix, Path* path);
  Route(Prefix* prefix, AS peerAS);
  ~Route();

  void setRoute(Prefix* prefix, Path* path);
  void setRoute(Prefix* prefix, AS peerAS);
  
  Path* path;
  Prefix* prefix;
  
  unsigned short refCount;

  int operator++();
  int operator--();
  int operator()(const Route* lhs, const Route* rhs) const;

  char* toString();
};

#endif//ROUTE_H
