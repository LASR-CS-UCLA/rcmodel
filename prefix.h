#ifndef PREFIX_H
#define PREFIX_H

#include <iostream>
#include <stdlib.h>
#include <unistd.h>
#include <string>
#include <stdio.h>
#include <ctype.h>

#include "hashtable.h"
#include "paths.h"

class Paths;
class HashTable;

class Prefix {
 public:
  Prefix();
  Prefix(const Prefix& source);
  Prefix(char* prefixString, size_t length);
  Prefix(unsigned int network, unsigned char length);
  ~Prefix();

  void init();

  void setPrefix(unsigned int network, unsigned char length);
  void setLength(unsigned char length);
  int parsePrefix(char* prefixString, size_t fieldLength);
  char* toString();

  unsigned int ipToNetAddr(char* ipString);
  char* netAddrToIP(unsigned int netAddr, char* ipString);

  /* apply the net mask to the network address, zeroing the host bits */
  void mask();

  bool operator==(const Prefix& right) const;
  bool operator!=(const Prefix& right) const;
  int operator()(const Prefix* lhs, const Prefix* rhs) const;

  void displayRoutes();
  void displayRoute(unsigned int ASnumber);
  void displayFirstHops();

  unsigned int network;
  unsigned char length;

  Paths* paths;

 private:
  char string[20];
};

extern bool debug;
//extern HashTable* PrefixList;

#endif//PREFIX_H
