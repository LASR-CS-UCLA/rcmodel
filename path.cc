#ifndef PATH_CC
#define PATH_CC

#include "path.h"

Path::Path() {
  length = 0;
  hops = 0;
}

Path::Path(unsigned short length, AS* hops) {
  this->length = length;
  this->hops = hops;
}

Path::Path(AS peerAS) {
  length = 1;
  hops = new AS[1];
  hops[0] = peerAS;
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


bool Path::operator==(const Path* rhs) const {
  return false;
}

bool Path::operator!=(const Path* rhs) const {
  return false;
}

/*int Path::operator()(const Path* lhs, const Path* rhs) const {
  if(lhs->hops[0] > rhs->hops[0]) {
    return 1;
  }
  if(lhs->hops[0] < rhs->hops[0]) {
    return -1;
  }
  return 0;
}
*/
char* Path::toString() {
  
}



#endif//PATH_CC
