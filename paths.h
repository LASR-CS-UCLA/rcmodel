#ifndef PATHS_H
#define PATHS_H

#include <assert.h>
#include <stdlib.h>

#define INIT_PATH_TABLE_SIZE  1

struct ASpath {
  unsigned short length;
  short* hop;
};

class Paths {
 public:
  Paths();
  ~Paths();
  
  char* toString();

  void addPath(ASpath* path);
  ASpath* hasPath(ASpath* path);
  ASpath* hasPath(short origin);

  ASpath** pathTable;
  int pathTableSize;
  int nPaths;

  short* origins;
};

#endif//PATHS_H
