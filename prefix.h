#ifndef PREFIX_H
#define PREFIX_H

#include <iostream.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

#include "as.h"
#include "hashtable.hh"

#define ROUTING_TABLE_SIZE 30

class AS;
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
  void mask();

  bool operator==(const Prefix& right) const;
  bool operator!=(const Prefix& right) const;

  int addRoute(int* ASpath, int ASpathLength, AS** ASlist);
  int hasRoute(unsigned int sourceAS);
  int getRoute(unsigned int sourceAS, AS*** route);

  void displayRoutes();
  void displayRoute(unsigned int ASnumber);
  void displayFirstHops();

  bool isLegit(AS* sourceAS, AS* thisAS, AS* prevAS);

  unsigned int network;
  unsigned char length;

  int* ASrouteLength;
  int numRoutes;

  AS** sourceASs;
  int numSourceASs;
  int sourceASsTableSize;

 private:
  char string[20];

  AS*** ASroute;
};

extern bool debug;
extern bool sourceOnly;
extern long long bogus;
extern HashTable* PrefixList;

#endif//PREFIX_H
