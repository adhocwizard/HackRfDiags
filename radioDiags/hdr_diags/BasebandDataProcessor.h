//**********************************************************************
// file name: BasebandDataProcessor.h
//**********************************************************************

#ifndef _BASEBANDDATAPROCESSOR_H_
#define _BASEBANDDATAPROCESSOR_H_

#include <stdint.h>
#include <pthread.h>
#include "AmModulator.h"
#include "FmModulator.h"
#include "WbFmModulator.h"
#include "SsbModulator.h"
#include "TcpServer.h"
#include "CircularBuffer.h"

// This is the size of each PCM buffer.
#define PCM_BLOCK_SIZE (512)

class BasebandDataProcessor
{
  public:

  enum modulatorType {None=0, Am=1, Fm=2, WbFm = 3, Lsb = 4, Usb = 5};
  enum streamStateType {Idle, Running};

  BasebandDataProcessor(void);
  ~BasebandDataProcessor(void);

  void setModulatorMode(modulatorType mode);
  void setAmModulator(AmModulator *modulatorPtr);
  void setFmModulator(FmModulator *modulatorPtr);
  void setWbFmModulator(WbFmModulator *modulatorPtr);
  void setSsbModulator(SsbModulator *modulatorPtr);

  void start(void);
  void stop(void);
  void getIqData(int8_t *bufferPtr,int32_t bufferLength);

  void displayInternalInformation(void);

private:

  //_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/
  // Utility functions.
  //_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/
  // This method coordinates the modulation process.
  void modulateBasebandData(int8_t *bufferPtr,uint32_t bufferLength);

  static void tcpConnectCallback(int socketDescriptor);
  static void basebandReaderProcedure(void *arg);

  //_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/
  // Attributes.
  //_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/_/
  // This is used to maintain streaming state.
  streamStateType streamState;

  // The modulator operating mode.
  modulatorType modulatorMode;

  // Modulator support.
  AmModulator *amModulatorPtr;
  FmModulator *fmModulatorPtr;
  WbFmModulator *wbFmModulatorPtr;
  SsbModulator *ssbModulatorPtr;

  // Thread support.
  bool readerRunning;
  bool timeTostopReaderThread;
  pthread_t basebandReaderThread;
  pthread_mutex_t writerLock;

  // Buffer support.
  CircularBuffer *circularBufferPtr;
  uint8_t *inputBufferPtr;
  uint8_t inputBuffer[PCM_BLOCK_SIZE*2];

  // Network support.
  int connectSocketDescriptor;
  TcpServer *networkInterfacePtr;
};

#endif // _BASEBANDDATAPROCESSOR_H_H_
