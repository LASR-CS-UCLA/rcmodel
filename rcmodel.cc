#include <fstream>
#include <bzlib.h>
#include <iostream>
using namespace std;

#include "doublelist.h"
#include "hashtable.h"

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

#define MAX_AS  65535

HashTable* PrefixList;
bool debug;

struct fromAS {
  unsigned short AS;
  short refCount;
};

struct LineFields {
  char* protocol;
  int time;
  char type;
  int peerIP;
  short peerAS;
  Prefix* prefix;
  ASpath path;
  // and others  
};

DoubleList<fromAS*>** intoAS = new DoubleList<fromAS*>*[MAX_AS];

ssize_t getline(char** linePtr, size_t* lineBufSize, BZFILE* bz2file);
int parseLine(char* lineBuf, LineFields* lineFields);
size_t parseField(char** lineBuf, char** field, char delimiter);
ASpath parseASpath(char* ASpathString, size_t length);

int main(int argc, char* argv[]) {
  PrefixList = new HashTable();

  //  intoAS = new DoubleList<fromAS>*[MAX_AS];
  for(int i = 0; i < MAX_AS; ++i) {
    intoAS[i] = new DoubleList<fromAS*>();
  }
  
  LineFields lineFields;  
  lineFields.protocol = new char[10];
  lineFields.prefix = NULL;

  /* File stuff */

  FILE* file;
  BZFILE* bz2file;
  char* filePath;

  char* lineBuf = NULL;
  size_t nBytes;
  int bzerror;

  filePath = argv[1];
  file = fopen(filePath, "r");

  if(file) {
    bz2file = BZ2_bzReadOpen(&bzerror, file, 0, 0, 0, 0);

    while(getline(&lineBuf, &nBytes, bz2file) > 0) {
      assert(parseLine(lineBuf, &lineFields));

      //      if(lineFields.path.hop[0] != ) continue;
      
      if(PrefixList->hasMember(lineFields.prefix)) {
	lineFields.prefix = PrefixList->getMember(lineFields.prefix);
      }
      else {
	PrefixList->insert(lineFields.prefix);
      }

      //      lineFields.prefix->addPath(lineFields.path.length, lineFields.path.hop);

      lineFields.prefix = NULL;

      //printf("AS path length: %u\n", lineFields.path.length);
      //  printf("AS path: ");
      //  for(int k = 0; k < lineFields.path.length; ++k) {
      //	printf("%d, ", lineFields.path.hop[k]);
      //      }
      //      printf("\n");
    }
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
	delete lineFields->prefix;
      }
      lineFields->prefix = new Prefix(field, size);
      break;
    case PATH:
      lineFields->path = parseASpath(field, size);
      //      printf("Parsed length %d\n", lineFields->path.length);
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

ASpath parseASpath(char* ASpathString, size_t length) {
  ASpath path;
  path.length = 0;

  int memLength = length / 3;
  memLength = memLength ? memLength : 1;

  assert( path.hop = (short*)malloc(memLength * sizeof(short)) );

  // some stupid stuff to do with square brackets. 
  // I should figure out why these are in the way.
  if(*ASpathString == '[') {
    return path;
  }

  // walk the string to find a token
  while(*ASpathString != 0 && path.length < length) {
    if(path.length >= memLength) {
      fprintf(stderr, "Expanding memory\n");
      memLength *= 2;
      assert(path.hop = (short*)realloc(path.hop, memLength * sizeof(short)));
    }

    // compare the token to the previous token
    if(path.hop[path.length - 1] != atoi(ASpathString)) {
      // store the token
      path.hop[path.length++] = atoi(ASpathString);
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
	return path;
      }
    }
  }
  
  // if, somehow, we wrote more elements than there were characters in the
  // string, we're in deep trouble and should be punished
  assert(path.length <= length);
  assert(path.length <= memLength);

  return path;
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
	fprintf(stderr, "errno %d\n", errno);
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

