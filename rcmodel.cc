#include <fstream>
#include <bzlib.h>
#include <iostream>
using namespace std;

#ifdef WITH_DMALLOC
#include "dmalloc_new.h"

#endif

#include "path.h"
#include "route.h"
#include "prefix.h"

#include "redblack.h"
#include "redblack.tcc"

#define FILE_BUFFER_SIZE 2048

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

#define MAX_AS  65535

RedBlackTree<Route, Route>* EternalRoutes = _NEW RedBlackTree<Route, Route>();
RedBlackTree<Path, Path>* PathTree = _NEW RedBlackTree<Path, Path>();
RedBlackTree<Path, Path>* EternalPaths = _NEW RedBlackTree<Path, Path>();

bool debug;

struct LineFields {
  char* protocol;
  int time;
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

int main(int argc, char* argv[]) {

  //  Prefix* tempPrefix = NULL;
  Route* tempRoute = NULL;
  Route* candidateRoute = NULL;
  Route* withdrawnRoute = _NEW Route();

  Path* tempPath = NULL;
  Path* candidatePath = NULL;
  Path* withdrawnPath = _NEW Path();
    
  LineFields lineFields;  
  lineFields.protocol = _NEW char[10];
  lineFields.prefix = NULL;
  lineFields.path = NULL;

  /* File stuff */

  FILE* file;
  BZFILE* bz2file;
  char* filePath;

  char* lineBuf = NULL;
  size_t nBytes;
  int bzerror;

  for(int i = 1; i < argc; ++i) {
    fprintf(stderr, "\nProcessing file %d of %d\n", i , argc - 1);
    
    filePath = argv[i];
    file = fopen(filePath, "r");

    if(file) {
      bz2file = BZ2_bzReadOpen(&bzerror, file, 0, 0, 0, 0);

      while(getline(&lineBuf, &nBytes, bz2file) > 0) {
	//	fprintf(stderr, lineBuf);
	
	assert(parseLine(lineBuf, &lineFields));

	switch(lineFields.type) {
	case TYPEB:
	case ANNOUNCE:
	  /* build a candidate path from the parsed path */
	  candidatePath = _NEW Path(lineFields.path);
	  candidateRoute = _NEW Route(lineFields.prefix, lineFields.path);
	  
	  /* attempt to insert it into the path tree */
	  tempPath = PathTree->insert(candidatePath);
	  tempRoute = EternalRoutes->insert(candidateRoute);

	  /* if the pointers don't match, then the path was already in */
	  /* the tree */
	  if(tempPath != candidatePath) {
	    tempPath->refCount++;
	    
	    fprintf(stderr, "Deleting 0x%x at line 115\n", (int)candidatePath);
	    delete candidatePath;
	  }

	  /* set candidatePath to NULL so that we don't try to delete it */
	  candidatePath = NULL;

	  if(tempRoute == candidateRoute) {
	    /* it's now the tree's responsibility to delete these */
	    lineFields.path = NULL;
	    lineFields.prefix = NULL;
	  }
	  else {
	    fprintf(stderr, "Deleting 0x%x at line 128\n", (int)candidateRoute);
	    delete candidateRoute;

	    fprintf(stderr, "%x\n", (int)lineFields.path);
	    fprintf(stderr, lineFields.path->toString());

	    fprintf(stderr, "Deleting 0x%x at line 134\n", (int)lineFields.path);
	    delete lineFields.path;
	    lineFields.path = NULL;

	    fprintf(stderr, "Deleting 0x%x at line 138\n", (int)lineFields.prefix);
	    delete lineFields.prefix;
	    lineFields.prefix = NULL;
	  }
	  
	  candidateRoute = NULL;
	  
	  break;

	case WITHDRAW:
	  withdrawnRoute->setRoute(lineFields.prefix, lineFields.peerAS);
	  tempRoute = EternalRoutes->lookup(EQUAL, withdrawnRoute);

	  if(tempRoute) {
	    withdrawnPath->setPath(tempRoute->path);

	    tempPath = PathTree->lookup(EQUAL, withdrawnPath);

	    if(tempPath->refCount > 0) {
	      tempPath->refCount--;
	    }
	    else {
	      fprintf(stderr, "RefCount would be negative, skipping.\n");
	    }
	  }
	  else {
	    fprintf(stderr, "Attempting to remove nonexistent path.\n");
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
    }

    printf("Eternal Paths: %d\nInstantaneous Routes: %d\n",
	   PathTree->count(), 
	   0);
    
  }

  fprintf(stderr, "\nDone.\n");
}

int parseLine(char* lineBuf, LineFields* lineFields) {
  char* field;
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
	fprintf(stderr, "Deleting 0x%x at line 214\n", (int)lineFields->prefix);
	delete lineFields->prefix;
      }
      lineFields->prefix = _NEW Prefix(field, size);
      break;
    case PATH:
      if(lineFields->path) {
	fprintf(stderr, "Deleting 0x%x at line 221\n", (int)lineFields->path);
	delete lineFields->path;
      }
      lineFields->path = parseASpath(field, size);
      /*      if(lineFields->path) {
	      printf("Parsed length %d\n", lineFields->path->length);
	}*/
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
      hops = _NEW AS[length];
      memcpy(hops, tempHops, length * sizeof(AS));
      
      return _NEW Path(length, hops);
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
    if(tempHops[length - 1] != atoi(ASpathString)) {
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
	  hops = _NEW AS[length];
	  memcpy(hops, tempHops, length * sizeof(AS));
	  
	  return _NEW Path(length, hops);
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
    hops = _NEW AS[length];
    memcpy(hops, tempHops, length * sizeof(AS));
    
    return _NEW Path(length, hops);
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
      //      fprintf(stderr, "Reading from bz2file...");
      nBytes = BZ2_bzRead(&bzerror, bz2file, lookaheadBuf, FILE_BUFFER_SIZE);
      
      /* call that tries to get more file after eos has been reached */
      if(eos && bzerror == BZ_SEQUENCE_ERROR) {
	return (-1);
      }

      if(bzerror != BZ_OK && bzerror != BZ_STREAM_END) {
	fprintf(stderr, "bzerror %d\n", bzerror);
	//	fprintf(stderr, "errno %d\n", errno);
	BZ2_bzReadClose(&bzerror, bz2file);
	exit(-2);
      }
      //      fprintf(stderr, " read %d bytes\n", nBytes);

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
    //    fprintf(stderr, "Searching for eol...");
    while(nBytesToCopy < nBytes && !eol) {
      /* check for end of line */
      if(*lookaheadPtr == '\n') {
	//	fprintf(stderr, " found eol");
	eol = true;
      }
      ++nBytesToCopy;
      ++lookaheadPtr;
    }

    eol |= eos;

    //    fprintf(stderr, "\n%d bytes to copy\n", nBytesToCopy);

    /* adjust the number of bytes remaning in the buffer */
    nBytes -= nBytesToCopy;
    assert(nBytes >= 0);

    /* if we have no more bytes left in the buffer to be read, reset the */
    /* lookahead pointer for the next trip through the read loop */
    
    if(nBytes == 0) {
      lookaheadPtr = lookaheadBuf;
    }

    //    fprintf(stderr, "Checking for available line buffer space...");
    //    fprintf(stderr, "\n%d bytes available", *lineBufSize - (linePtrCur - *linePtr));
    /* check to see if we have enough room in the line buffer */
    /* including an extra byte for null termination, if needed */
    if( (linePtrCur + nBytesToCopy) >= (*linePtr + *lineBufSize) ) {
      fprintf(stderr, "Growing the line buffer.\n");
      //      fprintf(stderr, "%s\n", *linePtr);
      /* allocate as necessary */
      //      fprintf(stderr, "%d bytes to copy\n", nBytesToCopy);
      *lineBufSize += 2 * nBytesToCopy;
      assert(*linePtr = (char*)realloc(*linePtr, *lineBufSize));
      //      fprintf(stderr, "%s\n", *linePtr);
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
