#ifndef PATH_CC
#define PATH_CC

#include <stdlib.h>
#include <assert.h>

#include "dmalloc_new.h"
#include "path.h"

Path::Path() {
  hops = NULL;
  length = 0;
  refCount = 0;
}

Path::Path(unsigned short length, AS* hops) {
  this->hops = hops;
  this->length = length;
  refCount = 1;
}

Path::Path(AS peerAS) {
  hops = _NEW AS[1];
  hops[0] = peerAS;

  length = 1;
  refCount = 1;
}

Path::Path(Path* path) {
  length = path->length;
  refCount = path->refCount;

  hops = _NEW AS[length];
  
  for(int i = 0; i < length; ++i) {
    hops[i] = path->hops[i];
  }
}

Path::~Path() {
  if(hops && hops != (void*)0xc5c5c5c5) {
    delete[] hops;
  }
  hops = NULL;
}


void Path::setPath(AS peerAS) {
  length = 1;
  if(hops) {
    hops[0] = peerAS;
  }
  else {
    hops = _NEW AS[1];
    hops[0] = peerAS;
  }
}

void Path::setPath(Path* path) {
  hops = path->hops;
  length = path->length;
  refCount = path->refCount;
}

bool Path::operator==(const Path* rhs) const {
  assert(false);
  return false;
}

bool Path::operator!=(const Path* rhs) const {
  assert(false);
  return false;
}

int Path::operator()(const Path* lhs, const Path* rhs) const {
  for(int i = 0; i < lhs->length && i < rhs->length; ++i) {
    if(lhs->hops[i] > rhs->hops[i]) {
      return 1;
    }
    if(lhs->hops[i] < rhs->hops[i]) {
      return -1;
    }
  }
  if(lhs->length > rhs->length) {
    return 1;
  }
  if(lhs->length < rhs->length) {
    return -1;
  }
  return 0;
}

char* Path::toString() {
  return "foo\n";
}



#endif//PATH_CC
