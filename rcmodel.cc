#include <fstream>
#include <bzlib.h>
#include <iostream>
using namespace std;

#define HOPS
#define PURGE

#include "dmalloc_new.h"

#include "path.h"
#include "route.h"
#include "interface.h"
#include "prefix.h"

#include "redblack.h"
#include "redblack.tcc"

#define FILE_BUFFER_SIZE 2048
#define PATH_BUF_SIZE    1024

#define PROTOCOL    0
#define TIME        1
#define TYPE        2
#define PEER_IP     3
#define PEER_AS     4
#define PREFIX      5
#define PATH        6

#define LAST_FIELD  6
#define DELIMITER  '|'

#define ANNOUNCE   'A'
#define WITHDRAW   'W'
#define TYPEB      'B'

#define JUNE        20030600

#define PURGE_WINDOW 604800  //seconds == 7 days

#define MAX_AS      65535
#define NUM_PEERS   29

AS peers[] = { 1, 10876, 11608, 1221, 1239, 12956, 15290, 16150, 1668, 2493,
	       2497, 267, 286, 2905, 2914, 293, 3130, 3257, 3356, 3549, 3557,
	       3561, 5511, 6539, 6939, 7018, 7911, 8121, 852 };


RedBlackTree<Route, Route>* EternalRoutes = new RedBlackTree<Route, Route>();
#ifdef PATHS
RedBlackTree<Path, Path>* PathTree = new RedBlackTree<Path, Path>();
#endif
#ifdef HOPS
RedBlackTree<Interface, Interface>* HopTree = new RedBlackTree<Interface, Interface>();
#endif

Interface* tempIface = NULL;
Interface* candidateIface = NULL;
Interface* withdrawnIface = new Interface();

bool debug;

int cacheMiss = 0;
int nPurged = 0;
int nStale = 0;

int totalCacheMisses = 0;
int totalPurged = 0;


struct LineFields {
  char* protocol;
  unsigned int time;
  char type;
  int peerIP;
  short peerAS;
  Prefix* prefix;
  Path* path;
  // and others  
};

ssize_t getline(char** linePtr, size_t* lineBufSize, BZFILE* bz2file);
int parseLine(char* lineBuf, LineFields* lineFields);
size_t parseField(char** lineBuf, char** field, char delimiter);
Path* parseASpath(char* ASpathString, size_t length);

void addHops(Path* path);
void removeHops(Path* path, unsigned int timestamp);

void purge(unsigned int timestamp);

FILE* outputInit(char* outputFilePath, int nFiles, AS peer);
void output(FILE* outputFile, char* filePath, int eternal, int instant);

int main(int argc, char* argv[]) {
  //  Prefix* tempPrefix = NULL;
  Route* tempRoute = NULL;
  Route* candidateRoute = NULL;
  Route* withdrawnRoute = new Route();

#ifdef PATHS
  Path* tempPath = NULL;
#endif
  Path* candidatePath = NULL;
  //  Path* withdrawnPath = new Path();
    
  LineFields lineFields;  
  lineFields.protocol = new char[10];
  lineFields.prefix = NULL;
  lineFields.path = NULL;

  int instantPaths = 0;
  int eternalPaths = 0;
  long long ops = 0;

  int foo = 0;
  int fooLast = 0;
  int fooDiff = 0;
  double fooPercent = 0;

  /* Arg stuff */

  FILE* argFile = NULL;
  argFile = fopen(argv[1], "r");
  assert(argFile);

  int nArgs = 0;
  int argListSize = 1;

  char* argPath = new char[PATH_BUF_SIZE];
  char** argList = (char**)malloc(argListSize * sizeof(char*));

  while((argPath = fgets(argPath, PATH_BUF_SIZE, argFile))) {
    argList[nArgs++] = argPath;
    
    while(*argPath && *argPath != EOF && *argPath != '\n') {
      ++argPath;
    }
    *argPath = 0;

    argPath = new char[PATH_BUF_SIZE];

    if(nArgs >= argListSize) {
      argListSize *= 2;
      argList = (char**)realloc(argList, argListSize * sizeof(char*));
    }
  }

  /* File stuff */

  FILE* file;
  BZFILE* bz2file;
  char* filePath;

  char* lineBuf = NULL;
  size_t nBytes;
  int bzerror;

  /* output stuff */
  char* outputFilePath = new char[PATH_BUF_SIZE];
  FILE* outputFile;

  //  FILE* pairs = fopen("pairs", "w");

  AS currentPeer;
  unsigned int currentTime;

  for(int j = 0; j < NUM_PEERS; ++j) {
    currentPeer = peers[j];
    currentTime = 0;

    snprintf(outputFilePath, PATH_BUF_SIZE, "data.%d.out", currentPeer);
    outputFile = outputInit(outputFilePath, argc - 1, currentPeer);

    //    for(int i = 1; i < argc; ++i) {
      //      filePath = argv[i];
    for(int i = 0; i < nArgs; ++i) {
      filePath = argList[i];
      fprintf(stderr, "\nProcessing \"%s\" (file %d of %d)\n",
	      filePath, i , nArgs);
      
      file = fopen(filePath, "r");
      assert(file);
      
      bz2file = BZ2_bzReadOpen(&bzerror, file, 0, 0, 0, 0);
      
      while(getline(&lineBuf, &nBytes, bz2file) > 0) {
	//printf(lineBuf);
	
	assert(parseLine(lineBuf, &lineFields));
	
	if(lineFields.peerAS != currentPeer) {
	  continue;
	}
	else {
	  ops++;
	}
	
	switch(lineFields.type) {
	case TYPEB:
	case ANNOUNCE:
	  /* build a candidate path from the parsed path */
	  candidateRoute = new Route(lineFields.prefix, lineFields.path);

#ifdef PATHS
	  candidatePath = new Path(lineFields.path);
#endif
#ifdef HOPS
	  addHops(lineFields.path);
#endif

	  /* the deletion of candidateRoute will handle the deletion of */
	  /* path and prefix */
	  
	  lineFields.path = NULL;
	  lineFields.prefix = NULL;
	  
	  /* attempt to insert it into the path tree */
	  tempRoute = EternalRoutes->insert(candidateRoute);
#ifdef PATHS
	  tempPath = PathTree->insert(candidatePath);
	  
	  /* if the pointers don't match, then the path was already in */
	  /* the tree */
	  if(tempPath != candidatePath) {
	    tempPath->refCount++;
	    
	    delete candidatePath;
	  }
	  else {
	    eternalPaths++;
	  }

	  /* set candidatePath to NULL so that we don't try to delete it */
	  candidatePath = NULL;

	  if(tempPath->refCount == 1) {
	    instantPaths++;
	  }
	  
	  assert(tempPath->refCount > 0);
#endif	  
	  
	  if(tempRoute && tempRoute != candidateRoute) {
	    if(tempRoute->active) {
#ifdef PATHS
	      tempPath = PathTree->lookup(EQUAL, tempRoute->path);

	      assert(tempPath->refCount);
	      tempPath->refCount--;
#endif
#ifdef HOPS
	      removeHops(tempRoute->path, lineFields.time);
#endif

	    }
	    tempRoute->replaceRoute(candidateRoute);
	    
	    delete candidateRoute;
	  }
	  
	  candidateRoute = NULL;
	  
	  break;
	  
	case WITHDRAW:
	  withdrawnRoute->setRoute(lineFields.prefix, lineFields.peerAS);
	  tempRoute = EternalRoutes->lookup(EQUAL, withdrawnRoute);
	  
	  if(tempRoute && tempRoute->active) {
	    tempRoute->active = false;
	    
#ifdef PATHS
	    tempPath = PathTree->lookup(EQUAL, tempRoute->path);
	    
	    assert(tempPath->refCount);
	    //	    if(tempPath->refCount) {
	    tempPath->refCount--;
	    
	    if(tempPath->refCount == 0) {
	      instantPaths--;
	    }
	    //	  }
	    //	    else {
	    // fprintf(stderr, "Path refCount would be negative, skipping.\n");
	    //	    }
	    
	    assert(tempPath->refCount >= 0);
#endif
#ifdef HOPS
	    removeHops(tempRoute->path, lineFields.time);
#endif	    
	  }
	  
	  break;
	  
	default:
	  /* this should probably never happen */
	  fprintf(stderr, "BGP UPDATE of type: %c.  Exiting.\n",
		  lineFields.type);
	  exit(-10);
	  break;
	}
	
      }
      
      fooLast = foo;
      foo = 0;

#ifdef PURGE
      purge(lineFields.time - PURGE_WINDOW);

      totalCacheMisses += cacheMiss;
      totalPurged += nPurged;
#endif

#ifdef PATHS
      RedBlackTree<Path, Path>::rbnode_t* current = PathTree->first();
      for(int i = 0; i < PathTree->count(); ++i) {
	if(current->value()->refCount > 0) {
	  ++foo;
	}
	current = PathTree->successor(current);
      }
#endif
#ifdef HOPS
      RedBlackTree<Interface, Interface>::rbnode_t* current = HopTree->first();
      for(int i = 0; i < HopTree->count(); ++i) {
	if(current->value()->refCount > 0) {
	  ++foo;
	}
	current = HopTree->successor(current);
      }
#endif

      fooDiff = foo - fooLast;


#ifdef PATHS
      fooPercent = 100.0 - 100.0 * (foo * 1.0 / PathTree->count() * 1.0);

      output(outputFile, filePath, PathTree->count(), foo);
      fprintf(stderr, "Debug:\neternal:\t%d\ninstant:\t%d\ncount:\t%d\nwalk:\t%d\t%+d\npercent:%f\n", eternalPaths, instantPaths, PathTree->count(), foo, fooDiff, fooPercent);
#endif
#ifdef HOPS
      fooPercent = 100.0 - 100.0 * (foo * 1.0 / HopTree->count() * 1.0);

      output(outputFile, filePath, HopTree->count(), foo);
      fprintf(stderr, "Debug:\ncount:\t%d\nwalk:\t%d\t%+d\npercent:%f\n", HopTree->count(), foo, fooDiff, fooPercent);
#endif

      fclose(file);
      fflush(outputFile);
      BZ2_bzReadClose(&bzerror, bz2file);

#ifdef PURGE
      fprintf(stderr, "Cache Misses:\t%d\nPurged:\t\t%d\nStale:\t\t%d\nTotal Misses:\t%d\nTotal Purges:\t%d\n", cacheMiss, nPurged, nStale, totalCacheMisses, totalPurged);

      cacheMiss = 0;
      nPurged = 0;
      nStale = 0;
#endif
    }

    fprintf(outputFile, "# Processed %lld lines relating to AS %d\n",
	    ops, currentPeer);
    fprintf(stderr, "# Processed %lld lines relating to AS %d\n",
	    ops, currentPeer);
    
    fclose(outputFile);

    EternalRoutes->destroy();
    delete candidateRoute;
    delete candidatePath;

#ifdef PATHS
    PathTree->destroy();
#endif
#ifdef HOPS
    /*    RedBlackTree<Interface, Interface>::rbnode_t* current = HopTree->first();
	  RedBlackTree<Interface, Interface>::rbnode_t* last = HopTree->last();

	  for(int i = 0; i < HopTree->count(); ++i) {
	  fprintf(pairs, "(%d, %d)\n", current->value()->from, current->value()->to);
	  current = HopTree->successor(current);
	  if(current == last) {
	  fprintf(stderr, "\nlast node reached\n");
	  }
	  }
	  
	  fclose(pairs);
    */
    HopTree->destroy();
#endif

    ops = 0;
    instantPaths = 0;
    eternalPaths = 0;
    fooLast = 0;
    foo = 0;
  }

  /* memory cleanup to mollify valgrind */

  // causes valgrind errors
  //  delete EternalRoutes;
  //  EternalRoutes = NULL;

  //  delete EternalPaths;
  //  EternalPaths = NULL;

  // causes valgrind errors
  //delete PathTree;
  //  PathTree = NULL;

  free(lineBuf);
  lineBuf = NULL;

  delete[] outputFilePath;
  outputFilePath = NULL;

  //  withdrawnPath->hops = NULL;
  //  delete withdrawnPath;
  //  withdrawnPath = NULL;
  //  withdrawnRoute->path = NULL;
  withdrawnRoute->prefix = NULL;
  delete withdrawnRoute;
  withdrawnRoute = NULL;
  
  delete[] lineFields.protocol; 

  
  delete lineFields.path;
  lineFields.path = NULL;

  delete lineFields.prefix;
  lineFields.prefix = NULL;

  fprintf(stderr, "\nDone.\n");
}

#ifdef PURGE
void purge(unsigned int time) {
  RedBlackTree<Interface, Interface>::rbnode_t* current = HopTree->first();
  for(int i = 0; i < HopTree->count(); ++i) {
    tempIface = current->value();
    if(tempIface->refCount <= 0 && ! tempIface->purged) { 
      if(tempIface->timestamp < time) {
	
	current->value()->purged = true;
	nPurged++;
      }
      else {
	nStale++;
      }
    }
    current = HopTree->successor(current);
  }
}
#endif

#ifdef HOPS
void addHops(Path* path) {
  for(int i = 1; i < path->length; ++i) {
    candidateIface = new Interface(path->hops[i-1], path->hops[i]);

    tempIface = HopTree->insert(candidateIface);
    tempIface->refCount++;

    if(tempIface != candidateIface) {
      delete candidateIface;
      
      if(tempIface->purged) {
	cacheMiss++;

	tempIface->purged = false;
      }
    }
  }
}

void removeHops(Path* path, unsigned int timestamp) {
  for(int i = 1; i < path->length; ++i) {
    withdrawnIface->setIface(path->hops[i-1], path->hops[i]);
    tempIface = HopTree->lookup(EQUAL, withdrawnIface);
    
    assert(tempIface->refCount);
    tempIface->refCount--;
    tempIface->timestamp = timestamp;
  }
}
#endif


FILE* outputInit(char* outputFilePath, int nFiles, AS peer) {
  FILE* outputFile = fopen(outputFilePath, "w");
  
  fprintf(outputFile, "# Processing %d files for AS %d\n", nFiles, peer);
  
  return outputFile;
}

void output(FILE* outputFile, char* inputFilePath, int eternal, int instant) {
  char dateStr[10];
  char hourStr[4];
  char minStr[4];
  
  double time;
  int i;

  while(!isdigit(*inputFilePath)) {
    inputFilePath++;
  }
  for(i = 0; *inputFilePath != '.'; ++i) {
    dateStr[i] = *(inputFilePath++);
  }
  dateStr[i] = 0;
  
  hourStr[0] = *(++inputFilePath);
  hourStr[1] = *(++inputFilePath);
  hourStr[3] = 0;

  minStr[0] = *(++inputFilePath);
  minStr[1] = *(++inputFilePath);
  minStr[3] = 0;

  time = (atoi(dateStr) - JUNE) + (atoi(hourStr)/24.0) + (atoi(minStr)/1440.0);

  /* The July Fix */
  if(time > 100) {
    time -= 70;
  }

  fprintf(outputFile, "%f\t%d\t%d\t%d\t%d\t%d\n", 
	  time, eternal, instant, cacheMiss, nPurged, nStale);
}

int parseLine(char* lineBuf, LineFields* lineFields) {
  char* field = lineBuf;
  size_t size;

  for(int i = 0; i <= LAST_FIELD && field; ++i) {
    size = parseField(&lineBuf, &field, DELIMITER);

    switch(i) {
    case PROTOCOL:
      memcpy(lineFields->protocol, field, size);
      break;
    case TIME:
      lineFields->time = atoi(field);
      break;
    case TYPE:
      lineFields->type = *field;
      break;
    case PEER_IP:
      lineFields->peerIP = lineFields->prefix->ipToNetAddr(field);
      break;
    case PEER_AS:
      lineFields->peerAS = atoi(field);
      break;
    case PREFIX:
      if(lineFields->prefix) {
	delete lineFields->prefix;
      }
      lineFields->prefix = new Prefix(field, size);
      break;
    case PATH:
      if(lineFields->path) {
	delete lineFields->path;
      }
      lineFields->path = parseASpath(field, size);
      break;

    default:
      return 0;
    };
  }
  return 1;
}


size_t parseField(char** lineBuf, char** field, char delimiter) {
  size_t j;
  *field = *lineBuf;

  for(j = 0; **lineBuf != delimiter && **lineBuf != '\n' && **lineBuf; ++j) {
    ++(*lineBuf);
  }
  **lineBuf = 0;
  ++(*lineBuf);

  return j;
}

Path* parseASpath(char* ASpathString, size_t size) {
  static unsigned short tempHopsLength = 8;
  static AS* tempHops = (AS*)malloc(tempHopsLength * sizeof(AS));
  assert(tempHops);
  
  AS* hops = 0;
  unsigned short length = 0;
  
  // some stupid stuff to do with square brackets. 
  // I should figure out why these are in the way.
  if(*ASpathString == '[') {
    if(length) {
      hops = new AS[length];
      memcpy(hops, tempHops, length * sizeof(AS));
      
      return new Path(length, hops);
    }

    return NULL;
  }

  // walk the string to find a token
  while(*ASpathString != 0 && length < size) {
    if(length >= tempHopsLength) {
      fprintf(stderr, "Expanding memory\n");
      tempHopsLength *= 2;
      assert(tempHops = (AS*)realloc(tempHops, tempHopsLength * sizeof(AS)));
    }

    // compare the token to the previous token
    if(length == 0 || tempHops[length - 1] != atoi(ASpathString)) {
      // store the token
      tempHops[length++] = atoi(ASpathString);
    }
    
    // skip to the next token
    do {
      ++ASpathString;
    }
    while(*ASpathString != ' ' && *ASpathString != 0);

    // avoiding the square brackets
    if(*ASpathString != 0) {
    //  do {
      ++ASpathString;
    //      }
    //      while(*ASpathString == '[');
      if(*ASpathString == '[') {
	if(length) {
	  hops = new AS[length];
	  memcpy(hops, tempHops, length * sizeof(AS));
	  
	  return new Path(length, hops);
	}
	return NULL;
      }
    }
  }
  
  // if, somehow, we wrote more elements than there were characters in the
  // string, we're in deep trouble and should be punished
  assert(length <= size);
  assert(length <= tempHopsLength);

  if(length) {
    hops = new AS[length];
    memcpy(hops, tempHops, length * sizeof(AS));
    
    return new Path(length, hops);
  }
  return NULL;
}

/* only works on one file at a time, must reach eof between files */
/* I should fix this */
ssize_t getline(char** linePtr, size_t* lineBufSize, BZFILE* bz2file) {
  static char* lookaheadBuf = 0;
  static char* lookaheadPtr = 0;
  static char* copyPtr = 0;
  static size_t nBytes = 0;
  static bool eos = false;
  static int bzerror;
  
  char* linePtrCur = *linePtr;
  size_t nBytesToCopy = 0;
  ssize_t totalBytesCopied = 0;
  bool eol = false;


  /* if the file stream pointer is null, or eof, bail */
  if(!bz2file) {
    fprintf(stderr, "Bombing out due to lack of file.\n");
    return -1;
  }
  
  /* ensure that we have a lookaheadBuffer, allocating as necessary */
  if(!lookaheadBuf) {
    /* allocate, checking to see if malloc fails */
    assert(lookaheadBuf = (char*)malloc(FILE_BUFFER_SIZE));
    lookaheadPtr = lookaheadBuf;
    copyPtr = lookaheadBuf;
  }

  /* ensure we have a line buffer, allocating as necessary */
  if(!*linePtr) {
    /* allocate, checking to see if malloc fails */
    assert(*linePtr = (char*)malloc(FILE_BUFFER_SIZE));
    *lineBufSize = FILE_BUFFER_SIZE;
    linePtrCur = *linePtr;
  }

  while(!eol) {
    if(lookaheadBuf == lookaheadPtr) {
      nBytes = BZ2_bzRead(&bzerror, bz2file, lookaheadBuf, FILE_BUFFER_SIZE);
      
      /* call that tries to get more file after eos has been reached */
      if(eos && bzerror == BZ_SEQUENCE_ERROR) {
	return (-1);
      }

      if(bzerror != BZ_OK && bzerror != BZ_STREAM_END) {
	fprintf(stderr, "bzerror %d\n", bzerror);

	BZ2_bzReadClose(&bzerror, bz2file);
	exit(-2);
      }

      eos = false;
      if(bzerror == BZ_STREAM_END) {
	/* we've reached the end of the stream */
	eos = true;
      }
      
      assert(bzerror == BZ_OK || eos);
    }
    
    /* start couting the number of bytes to copy */
    nBytesToCopy = 0;
    /* as long as we have fewer bytes to copy than we just read */

    while(nBytesToCopy < nBytes && !eol) {
      /* check for end of line */
      if(*lookaheadPtr == '\n') {
	eol = true;
      }
      ++nBytesToCopy;
      ++lookaheadPtr;
    }

    eol |= eos;

    /* adjust the number of bytes remaning in the buffer */
    nBytes -= nBytesToCopy;
    assert(nBytes >= 0);

    /* if we have no more bytes left in the buffer to be read, reset the */
    /* lookahead pointer for the next trip through the read loop */
    
    if(nBytes == 0) {
      lookaheadPtr = lookaheadBuf;
    }

    /* check to see if we have enough room in the line buffer */
    /* including an extra byte for null termination, if needed */
    if( (linePtrCur + nBytesToCopy) >= (*linePtr + *lineBufSize) ) {
      fprintf(stderr, "Growing the line buffer.\n");

      /* allocate as necessary */
      *lineBufSize += 2 * nBytesToCopy;
      assert(*linePtr = (char*)realloc(*linePtr, *lineBufSize));

      fprintf(stderr, "Line buffer is now %d bytes.\n", *lineBufSize);
    }
    
    /* copy the actual bytes, updating linePtrCur to reflect the copy */
    memcpy(linePtrCur, copyPtr, nBytesToCopy);
    linePtrCur += nBytesToCopy;
    totalBytesCopied += nBytesToCopy;
    copyPtr = lookaheadPtr;

    /* if we've reached the end of line, null terminate the buffer */
    if(eol) {
      *linePtrCur = '\0';
    }
  }
  
  return totalBytesCopied;
}

REDBLACK_SENTINEL(Route);
REDBLACK_TEMPLATE_DECL(Route, Route);

REDBLACK_SENTINEL(Path);
REDBLACK_TEMPLATE_DECL(Path, Path);

REDBLACK_SENTINEL(Interface);
REDBLACK_TEMPLATE_DECL(Interface, Interface);
