#ifndef INTERFACE_CC
#define INTERFACE_CC

#include "interface.h"

Interface::Interface() {
  from = 0;
  to = 0;
  refCount = 0;
  timestamp = 0;
  purged = false;
}

Interface::Interface(AS from, AS to) {
  this->from = from;
  this->to = to;
  refCount = 0;
  timestamp = 0;
  purged = false;
}

Interface::~Interface() {
}

void Interface::setIface(AS from, AS to) {
  this->from = from;
  this->to = to;
  refCount = 0;
  timestamp = 0;
  purged = false;
}

int Interface::operator()(const Interface* lhs, const Interface* rhs) const {
  if(lhs->from > rhs->from) {
    return 1;
  }
  if(lhs->from < rhs->from) {
    return -1;
  }
  if(lhs->to > rhs->to) {
    return 1;
  }
  if(lhs->to < rhs->to) {
    return -1;
  }
  return 0;
}

#endif//INTERFACE_CC
