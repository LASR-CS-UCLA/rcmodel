#ifndef PREFIX_CC
#define PREFIX_CC

#include "prefix.h"

Prefix::Prefix() {
  init();
}

/* set prefix using character string and string length */
Prefix::Prefix(char* prefixString, size_t length) {
  init();
  if(parsePrefix(prefixString, length)) {
    exit(-17);
  }
}

/* set prefix from integer network address and prefix length */
Prefix::Prefix(unsigned int network, unsigned char length) {
  init();
  setPrefix(network, length);
}

Prefix::Prefix(const Prefix& source) {
  fprintf(stderr, "Fix copy constructor.\n");
  exit(-1);
}

Prefix::~Prefix() {
  //  delete paths;
}


/* handle all the initialization functionality common to the constructors */
void Prefix::init() {
  network = 0;
  length = 0;

  //  paths = new Paths();

  memset(string, 0, 20);
}

/* parse the prefix character string */
int Prefix::parsePrefix(char* prefixString, size_t fieldLength) {
  int i = 0;
  
  // look, in a cleverly chosen range, for the '/' characher
  for(i = 7; i <= 16 && prefixString[i-1] != '/'; ++i) {
    if(prefixString[i] == '/') {
      prefixString[i] = 0;
      // convert the address into an int and save it
      network = ipToNetAddr(prefixString);
      prefixString[i] = '/';
    }
  }

  // if we missed, we should return some sort of error
  if(i <= 7 || i > 16) {
    fprintf(stderr, "Error in parsing prefix: %s\n", prefixString);
    fprintf(stderr, "diagnostics: i = %d\n", i);
    return -17;
  }
   
  // otherwise, copy the prefix length from after the '/'
  length = (unsigned char) atoi(prefixString + i);  
  
  mask();
  sprintf(string, "%s/%hhu", netAddrToIP(network, string), length);
  string[19] = 0;

  return 0;
}

void Prefix::setPrefix(unsigned int network, unsigned char length) {
  this->network = network;
  this->length = length;
  
  mask();
  sprintf(string, "%s/%hhu", netAddrToIP(network, string), length);
  string[19] = 0;
}

void Prefix::setLength(unsigned char length) {
  this->length = length;
  
  mask();
  sprintf(string, "%s/%hhu", netAddrToIP(network, string), length);
  string[19] = 0;
}

char* Prefix::toString() {
  return string;
}

bool Prefix::operator==(const Prefix& right) const {
  fprintf(stderr, "Testing prefix equality\n");
  return (right.length == length && right.network == network);
}

bool Prefix::operator!=(const Prefix& right) const {
  return !(right == *this);
}

int Prefix::operator()(const Prefix* lhs, const Prefix* rhs) const {
  if(lhs->network > rhs->network) {
    return 1;
  }
  if(lhs->network < rhs->network) {
    return -1;
  }
  return lhs->length- rhs->length;
}

// expects a dot delimited IPv4 address followed by the null byte
unsigned int Prefix::ipToNetAddr(char* ipString) {
  unsigned int netAddr = 0;
  unsigned int octet = 0;

  for(int i = 0; i <= 15 && ipString[i] != 0; ++i) {
    if(!isdigit(ipString[i])) {
      netAddr |= octet;
      netAddr <<= 8;
      octet = 0;
    }
    else {
      octet = octet * 10 + (ipString[i] - 48);
    }
  }

  return netAddr | octet;
}

//expects a network ordered integer address
char* Prefix::netAddrToIP(unsigned int netAddr, char* ipString) {
  char* octet = (char*) &netAddr;
  sprintf(ipString, "%hhu.%hhu.%hhu.%hhu", octet[3], octet[2], octet[1], octet[0]);
  return ipString;
}

void Prefix::mask() {
  network &= (~0 << 32 - length);
}

void Prefix::displayRoutes() {
  /*  for(int i = 0; i < numRoutes; ++i) {
    printf("Route length is: %d\nRoute: ", ASrouteLength[i]);
    
    for(int j = 0; j < ASrouteLength[i]; ++j) {
      if(j) {
        printf(", ");
      }
      ASroute[i][j]->displayASnumber();
    }
    printf("\n");
    }*/
}

void Prefix::displayRoute(unsigned int ASnumber) {
  /*  for(i = 0; i < numRoutes && !route; ++i) {
    if(ASroute[i][0]->ASnumber == ASnumber) {
      route = ASroute[i];
      routeLength = ASrouteLength[i];
    }
  }

  if(route) {
    printf("Route for prefix: %s\n", toString());
    for(int j = 0; j < routeLength; ++j) {
      if(j) {
        printf(", ");
      }
      route[j]->displayASnumber();
    }
    printf("\n");
  }
  else {
    fprintf(stderr, "No route found.\n");
  }
  */
}

void Prefix::displayFirstHops() {
  /*  for(int i = 0; i < numRoutes; ++i) {
    ASroute[i][0]->displayASnumber();
    printf(", ");
  }
  printf("\n");
  */
}


#endif//PREFIX_CC
