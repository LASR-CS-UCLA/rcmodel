#ifndef ROUTE_H
#define ROUTE_H

#include "path.h"
#include "prefix.h"

class Prefix;

class Route {
 public:
  Route();
  Route(Route* route);
  Route(Route& route);
  Route(Prefix* prefix, Path* path);
  Route(Prefix* prefix, AS peerAS);
  ~Route();

  void replaceRoute(Route* route);

  //  void setRoute(Prefix* prefix, Path* path);
  void setRoute(Prefix* prefix, AS peerAS);
  
  //  int operator++();
  //  int operator--();
  int operator()(const Route* lhs, const Route* rhs) const;
  Route* operator=(const Route* rhs);

  char* toString();

  Prefix* prefix;
  Path* path;
  bool active;
};

#endif//ROUTE_H
