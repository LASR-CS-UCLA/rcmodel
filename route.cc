#ifndef ROUTE_CC
#define ROUTE_CC

#include <stdio.h>
#include <stdlib.h>

#include "dmalloc_new.h"
#include "route.h"

Route::Route() {
  prefix = 0;
  path = 0;
  refCount = 0;
}

Route::Route(Prefix* prefix, Path* path) {
  this->prefix = prefix;
  this->path = path;
  refCount = 1;
}

Route::Route(Prefix* prefix, AS peerAS) {
  this->prefix = prefix;
  path = new Path(peerAS);
  refCount = 0;
}

Route::~Route() {
  if(prefix) {
    delete prefix;
    prefix = NULL;
  }    

  if(path) {
    delete path;
    path = NULL;
  }
}

void Route::setRoute(Prefix* prefix, Path* path) {
  assert(false);
  this->prefix = prefix;
  this->path = path;
  refCount = 1;
}

void Route::setRoute(Prefix* prefix, AS peerAS) {
  this->prefix = prefix;
  if(path) {
    path->setPath(peerAS);
  }
  else {
    path = new Path(peerAS);
  }
}

int Route::operator++() {
  if(refCount++ == 0) {
    fprintf(stderr, "Reference count exceeded.  Exiting.\n%s", toString());
    exit(-1);
  }
  return refCount;
}

int Route::operator--() {
  if(--refCount == 0) {
    fprintf(stderr, "Reference count is negative.  Exiting.\n%s", toString());
    exit(-1);
  }
  return refCount;
}

int Route::operator()(const Route* lhs, const Route* rhs) const {
  if(lhs->path->hops[0] > rhs->path->hops[0]) {
    return 1;
  }
  if(lhs->path->hops[0] < rhs->path->hops[0]) {
    return -1;
  }
  
  return lhs->prefix->operator()(lhs->prefix, rhs->prefix);
}


char* Route::toString() {
  char* string = new char[64];
  
  sprintf(string, "Route::toString() unimplemented");
  
  return string;
}

#endif//ROUTE_CC
