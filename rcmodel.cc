#include <fstream>
#include <bzlib.h>
#include <iostream>
using namespace std;

#include "hashtable.h"

#define FILE_BUFFER_SIZE 2048

HashTable* PrefixList;
bool debug;

// remove soon
bool sourceOnly;
long long int bogus;

ssize_t getline(char** linePtr, size_t* lineBufSize, BZFILE* bz2file);

int main(int argc, char* argv[]) {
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
    //    fprintf(stderr, "errno %d\n", errno);
    /*    while(bzerror == BZ_OK) {
	  nBytes = BZ2_bzRead(&bzerror, bz2file, lineBuf, FILE_BUFFER_SIZE);
	  cout << lineBuf;
	  }
	  if(bzerror == BZ_STREAM_END) {
	  BZ2_bzReadClose (&bzerror, bz2file);
	  exit(0);
	  }
    */
    while(getline(&lineBuf, &nBytes, bz2file) > 0) {
      //      int error = ferror(file);
      //      fprintf(stderr, "ferror(file) %d, errno %d\n", error, errno);
      printf("%s", lineBuf);
      //      exit(0);
    }
  }
 
  //  cerr << "I failed!" << endl;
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
	//	eol = true;  //???? //This needs to be fixed.
	eos = true;
	fprintf(stderr, "End of stream\n");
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

