#ifndef PATH_CC
#define PATH_CC

#include "path.h"

Path::Path() {

}

Path::Path(unsigned short length, AS* hops) {
  this->length = length;
  this->hops = hops;
}

Path::~Path() {

}

bool Path::operator==(const Path* rhs) const {
  
}

bool Path::operator!=(const Path* rhs) const {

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
