#ifndef PATH_H
#define PATH_H

typedef unsigned short AS;

class Path {
 public:
  Path();
  Path(unsigned short length, AS* hops);
  Path(AS peerAS);

  Path(Path* path);

  ~Path();

  void setPath(AS peerAS);
  void setPath(Path* path);

  bool operator==(const Path* rhs) const;
  bool operator!=(const Path* rhs) const;
  int operator()(const Path* lhs, const Path* rhs) const;

  char* toString();

  unsigned short length;
  AS* hops;

  unsigned short refCount;

};

#endif//PATH_H
