#ifndef PREFIX_CC
#define PREFIX_CC

#include "prefix.h"

Prefix::Prefix() {
  init();
}

Prefix::Prefix(const Prefix& source) {
  fprintf(stderr, "Please update copy constructor.  \n");
  exit(-1);

  if(debug)
    fprintf(stderr, "Calling the copy constructor.\n");
  network = source.network;
  length = source.length;
  numRoutes = source.numRoutes;
  strncpy(string, source.string, 20);

  ASroute = new AS**[ROUTING_TABLE_SIZE];
  ASrouteLength = new int[ROUTING_TABLE_SIZE];
  
  memset(ASroute, 0, ROUTING_TABLE_SIZE * sizeof(AS*));
  memset(ASrouteLength, 0, ROUTING_TABLE_SIZE * sizeof(int));

  if(debug)
    fprintf(stderr, "With %d routes.\n", numRoutes);

  for(int i=0; i < ROUTING_TABLE_SIZE && source.ASrouteLength[i]; ++i) {
    ASrouteLength[i] = source.ASrouteLength[i];

    if(debug)
      fprintf(stderr, "Route length is: %d\n", ASrouteLength[i]);
    
    if(ASrouteLength[i] > 0) {
      ASroute[i] = (AS**)realloc(ASroute[i], ASrouteLength[i] * sizeof(AS*));
      if(ASroute[i] == NULL) {
        fprintf(stderr, "realloc failed. Giving up.\n");
	exit(-15);
      }

      for(int j=0; j < ASrouteLength[i]; ++j) {
	ASroute[i][j] = source.ASroute[i][j];
      }
    }
  }
}

// parse out the advertised prefixes
Prefix::Prefix(char* prefixString, size_t length) {
  init();
  if(parsePrefix(prefixString, length)) {
    exit(-17);
  }
}


Prefix::Prefix(unsigned int network, unsigned char length) {
  init();
  setPrefix(network, length);
}

Prefix::~Prefix() {
  if(debug)
    fprintf(stderr, "Number of routes during destruction: %d\n", numRoutes);
  for(int i = 0; i < numRoutes; ++i) {
    if(ASroute[i]) {
      free(ASroute[i]);
      ASroute[i] = NULL;
    }
  }

  delete[] ASroute;
  delete[] ASrouteLength;
  delete[] sourceASs;

  //  delete string;
}

void Prefix::init() {
  network = 0;
  length = 0;
  numRoutes = 0;
  numSourceASs = 0;
  sourceASsTableSize = 2;

  ASroute = new AS**[ROUTING_TABLE_SIZE];
  ASrouteLength = new int[ROUTING_TABLE_SIZE];
  sourceASs = new AS*[sourceASsTableSize];
  
  memset(string, 0, 20);
  memset(ASroute, 0, ROUTING_TABLE_SIZE * sizeof(AS**));
  memset(ASrouteLength, 0, ROUTING_TABLE_SIZE * sizeof(int));
  memset(sourceASs, 0, sourceASsTableSize * sizeof(AS*));
}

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
  return (right.length == length && right.network == network);
}

bool Prefix::operator!=(const Prefix& right) const {
  return !(right == *this);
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

int Prefix::addRoute(int* ASpath, int ASpathLength, AS** ASlist) {
  /*  if(debug) {
      cerr << "Number of routes is currently: " << numRoutes << endl;
      cerr << "Trying to add another...";
      } */
  if(numRoutes >= ROUTING_TABLE_SIZE) {
    fprintf(stderr, "Routing table full.  Can't add new route.\n");
    return -9;
  }
  /*  if(debug)
      cerr << "Success." << endl; */
  
  ASroute[numRoutes] = (AS**)realloc(ASroute[numRoutes], 
				     ASpathLength * sizeof(AS*));
  
  for(int i = 0; i < ASpathLength; ++i) {
    ASroute[numRoutes][i] = ASlist[ASpath[i]];
  }

  ASrouteLength[numRoutes] = ASpathLength;

  ++numRoutes;

  for(int k = 0; k < numSourceASs; ++k) {
    if(sourceASs[k] == ASlist[ASpath[ASpathLength-1]]) {
      return 0;
    }
  }
  
  if(numSourceASs >= sourceASsTableSize) {
    sourceASsTableSize *= 2;
    sourceASs = (AS**)realloc(sourceASs, sourceASsTableSize * sizeof(AS*));
    if(!sourceASs) {
      fprintf(stderr, "realloc failed\n");
      exit(-6);
    }
  }

  //  cerr << toString() << " advertised by " << ASlist[ASpath[ASpathLength-1]]->ASnumber << endl;

  sourceASs[numSourceASs++] = ASlist[ASpath[ASpathLength-1]];

  //  cerr << toString() << " now hase " << numSourceASs << " source ASs." << endl;

  return 0;
}

int Prefix::hasRoute(unsigned int sourceAS) {
  for(int i = 0; i < numRoutes; ++i) {
    if(ASroute[i][0]->ASnumber == sourceAS) {
      return ASrouteLength[i];
    }
  }
  return 0;
}

int Prefix::getRoute(unsigned int sourceAS, AS*** route) {
  for(int i = 0; i < numRoutes; ++i) {
    if(ASroute[i][0]->ASnumber == sourceAS) {
      *route = ASroute[i];
      return ASrouteLength[i];
    }
  }
  return 0;
}

void Prefix::mask() {
  network &= (~0 << 32 - length);
}

void Prefix::displayRoutes() {
  for(int i = 0; i < numRoutes; ++i) {
    printf("Route length is: %d\nRoute: ", ASrouteLength[i]);
    
    for(int j = 0; j < ASrouteLength[i]; ++j) {
      if(j) {
        printf(", ");
      }
      ASroute[i][j]->displayASnumber();
    }
    printf("\n");
  }
}

void Prefix::displayRoute(unsigned int ASnumber) {
  AS** route = NULL;
  int i;
  int routeLength;
  
  for(i = 0; i < numRoutes && !route; ++i) {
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
}

void Prefix::displayFirstHops() {
  for(int i = 0; i < numRoutes; ++i) {
    ASroute[i][0]->displayASnumber();
    printf(", ");
  }
  printf("\n");
}

bool Prefix::isLegit(AS* sourceAS, AS* thisAS, AS* prevAS) {
  bool legit = false;
  int i;
  
  //  cerr << "Looking for match to: " << sourceAS->ASnumber << endl;

  if(!sourceOnly) {
    /* find the route the true source would use */
    for(i = 0; i < numRoutes && sourceAS->ASnumber != ASroute[i][0]->ASnumber; ++i) {
    }
    
    if(i >= numRoutes) {
      //    cerr << "Trouble..." << endl;
      
      /*Prefix* prototype = new Prefix();
	Prefix* prefix = NULL;
	
	prototype->setPrefix(network, length);
	
	for(int j = length-1; j >= 0 && !prefix; --j) {
	prototype->setLength(j);
	prefix = PrefixList->getMember(prototype);
	}
	
	delete prototype;
	
	if(prefix) {
	return prefix->isLegit(sourceAS, thisAS, prevAS);
	}*/
      //    cerr << "Source AS: " << sourceAS->ASnumber << " not found." << endl;
      //    cerr << "Can't route from " << sourceAS->ASnumber << " to "
      // << prototype->toString() << endl;    
      //cerr << "Skipping." << endl;
      ++bogus;
      return false;
    }
    
    for(int j = 1; j < ASrouteLength[i]; ++j) {
      if(ASroute[i][j-1] == prevAS && ASroute[i][j] == thisAS) {
	legit = true;
      }
    }
  }
  else{
    /* I need to do this for all the routes that this AS uses */
    for(i = 0; i < numRoutes; ++i) { /* this is wrong */
      for(int j = 1; j < ASrouteLength[i]; ++j) {
	if(ASroute[i][j-1] == prevAS && ASroute[i][j] == thisAS) {
	  legit = true;
	}
      }
    }
  }
  
  return legit;
}

#endif//PREFIX_CC
