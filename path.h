#ifndef PATH_H
#define PATH_H

class Path {
 public:
  Path();
  ~Path();

  bool operator==(const Path* rhs) const;
  bool operator!=(const Path* rhs) const;

  char* toString();

  unsigned short length;
  short* hops;
};

#endif//PATH_H
