#ifndef PATH_CC
#define PATH_CC

#include <stdlib.h>
#include <assert.h>

#include "path.h"

Path::Path() {
  length = 0;
  hops = 0;
  refCount = 0;
}

Path::Path(unsigned short length, AS* hops) {
  this->length = length;
  this->hops = hops;
  refCount = 1;
}

Path::Path(AS peerAS) {
  length = 1;
  refCount = 1;

  hops = new AS[1];
  hops[0] = peerAS;
}

Path::Path(Path* path) {
  length = path->length;
  refCount = path->refCount;

  hops = new AS[length];

  for(int i = 0; i < length; ++i) {
    hops[i] = path->hops[i];
  }
}

Path::~Path() {
  delete[] hops;
}



void Path::setPath(AS peerAS) {
  length = 1;
  if(hops) {
    hops[0] = peerAS;
  }
  else {
    hops = new AS[1];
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
  return NULL;
}



#endif//PATH_CC
