#ifndef AS_CC
#define AS_CC

#include "as.h"

AS::AS() {
  ASpeers = new DoubleList<AS*>();
  isAsipre = false;
  init();
}

AS::AS(int ASnumber) :ASnumber(ASnumber) {
  ASpeers = new DoubleList<AS*>();
  isAsipre = true;
  init();  
} 

AS::~AS() {
  delete ASpeers;
}

void AS::init() {
  isRouteViewsNeighbor = false;
  isDegreeOne = false;
  vcDegree = 0;
  singlyHomedSrc = NULL;
  validPeeringPoints = NULL;
  numValidPeeringPoints = NULL;
  sizeValidPeeringPoints = NULL;

  /*  validPeeringPoints = (AS***)realloc(validPeeringPoints, 
      sizeValidPeeringPoints * sizeof(AS**));
      
      if(validPeeringPoints == NULL) {
      cerr << "realloc failed. Giving up." << endl;
      exit(-25);
      }
      
      memset(validPeeringPoints, 0, sizeValidPeeringPoints * sizeof(AS**));*/
}

int AS::addValidPeeringPoint(int outof, int into) {
  if(isValidPeeringPoint(outof, into)) {
    return 0;
  }

  if(numValidPeeringPoints[outof] == sizeValidPeeringPoints[outof]) {
    if(sizeValidPeeringPoints[outof]) {
      sizeValidPeeringPoints[outof] *= 2;
    }
    else {
      sizeValidPeeringPoints[outof] = 1;
    }
  }

  validPeeringPoints[outof] = (int*)realloc(validPeeringPoints[outof], 
					    sizeValidPeeringPoints[outof] * 
					    sizeof(int));
  
  if(validPeeringPoints[outof] == NULL) {
    fprintf(stderr, "realloc failed. Giving up.\n");
    exit(-35);
  }

  validPeeringPoints[outof][numValidPeeringPoints[outof]] = into;

  return numValidPeeringPoints[outof] += 1;
}

bool AS::isValidPeeringPoint(int outof, int into) {
  for(int i = 0; i < numValidPeeringPoints[outof]; ++i) {
    if(validPeeringPoints[outof][i] == into) {
      return true;
    }
  }
  return false;
}

int AS::displayASnumber() {
  printf("%d", ASnumber);
  
  return ASnumber;
}

int AS::displayASpeers() {
  ASpeers->walkInit();

  // cout << "AS: " << ASnumber << " connects to:";
  printf("%d", ASnumber);
  
  for(AS* as = ASpeers->walk(); as != NULL; as = ASpeers->walk()) {
    printf(" %d", as->ASnumber);
  }
  printf("\n");

  return ASpeers->count();
}

bool AS::operator==(const AS& right) const {
  return (right.ASnumber == ASnumber);
}

bool AS::isFiltered(Prefix* source, Prefix* destination, AS* prevHop) {
  if(!isAsipre) {
    return false;
  }

  bool filtered = true;

  for(int i = 0; i < source->numSourceASs && filtered; ++i) {
    if(destination->isLegit(source->sourceASs[i] , this, prevHop)) {
      filtered = false;
    }
  }

  return filtered;
}

#endif//AS_CC
