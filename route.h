#ifndef ROUTE_H
#define ROUTE_H

class Path;
class Prefix;

class Route {
 public:
  Route();
  Route(Prefix* prefix, Path* path);
  ~Route();
  
  Path* path;
  Prefix* prefix;
  
  unsigned short refCount;

  int operator++() const;
  int operator--() const;
  int operator()(const Route* lhs, const Route* rhs) const;

  char* toString();
};

#endif//ROUTE_H
