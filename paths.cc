#ifndef PATHS_CC
#define PATHS_CC

#include "paths.h"

Paths::Paths() {
  pathTableSize = INIT_PATH_TABLE_SIZE;

  pathTable = (ASpath**)malloc(pathTableSize * sizeof(ASpath*));
  origins = (short*)malloc(pathTableSize * sizeof(short));

  nPaths = 0;

  assert(pathTable);
  assert(origins);
}

Paths::~Paths() {
  free(pathTable);
  free(origins);

  pathTable = NULL;
  origins = NULL;
}

void Paths::addPath(ASpath* path) {
  if(nPaths >= pathTableSize) {
    pathTableSize *= 2;
    
    pathTable = (ASpath**)realloc(pathTable, pathTableSize * sizeof(ASpath*));
    origins = (short*)realloc(origins, pathTableSize * sizeof(short));

    assert(pathTable);
    assert(origins);
  }

  origins[nPaths] = path->hop[0];
  pathTable[nPaths++] = path;
}

ASpath* Paths::hasPath(ASpath* path) {
  return hasPath(path->hop[0]);
}

ASpath* Paths::hasPath(short origin) {
  for(int i = 0; i < nPaths; ++i) {
    if(origin == origins[i]) {
      return pathTable[i];
    }
  }
  return NULL;
}



#endif//PATHS_CC
