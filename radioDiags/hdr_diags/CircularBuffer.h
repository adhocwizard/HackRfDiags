/***********************************************************************
 File Name: EmitterLocator.h     
*************************************************************************/
#include <stdint.h>
#include <pthread.h>

#ifndef __CIRCULARBUFFER_H__
#define __CIRCULARBUFFER_H__

/*************************************************************************
 defines    
*************************************************************************/
#define MAXIMUM_BUFFER_SIZE_IN_BYTES (131072)

/*************************************************************************
 structure definitions     
*************************************************************************/     

/*************************************************************************
 function prototypes     
*************************************************************************/
class CircularBuffer
{
  public:

  CircularBuffer(uint32_t bufferSizeInBytes);
  ~CircularBuffer(void);

  uint32_t writeData(uint8_t *bufferPtr,uint32_t byteCount);

  uint32_t readData(uint8_t **bufferPtrPtr,uint32_t byteCount,
                    uint8_t fillByte);

  void displayInternalInformation(char **displayBufferPtrPtr);

  private:

  //_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/
  // Utility functions.
  //_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/

  //_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/
  // Attributes.
  //_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/
  uint32_t bufferSizeInBytes;
  uint32_t availableSpace;
  uint32_t bytesStored;
  uint32_t writerIndex;
  uint32_t readerIndex;
  uint8_t *bufferPtr;

  // Statistics.
  uint32_t bytesWritten;
  uint32_t bytesRead;
  uint32_t bytesDiscarded;
  uint32_t bytesAdded;

  // Mutual exclusion support.
  pthread_mutex_t lock;
};

#endif // __CIRCULARBUFFER_H__
