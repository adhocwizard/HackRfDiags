//**************************************************************************
// file name: BasebandDataProcessor.cc
//**************************************************************************

#include <stdio.h>
#include <sys/select.h>
#include <sys/time.h>
#include <unistd.h>
#include <string.h>

#include "CircularBuffer.h"
#include "BasebandDataProcessor.h"

static BasebandDataProcessor *mePtr;

extern void nprintf(FILE *s,const char *formatPtr, ...);

/**************************************************************************

  Name: tcpConnectCallback

  Purpose: The purpose of this function is to handle remote connection
  events from a TcpServer object.

  Calling Sequence: connectCallback(socketDescripTor)

  Inputs:

    socketDescripTor - A file descriptor associated with the remote
    connection.

  Outputs:

    None.

**************************************************************************/
void BasebandDataProcessor::tcpConnectCallback(int socketDescriptor)
{

  // The reader procedure needs this.
  mePtr->connectSocketDescriptor = socketDescriptor;

  // Launch the reader procedure.
  pthread_create(
      &mePtr->basebandReaderThread,
      0,
      (void *(*)(void *))mePtr->basebandReaderProcedure,
      0);

  return;

} // tcpConnectCallback

/**************************************************************************

  Name: BasebandDataProcessor

  Purpose: The purpose of this function is to serve as the constructor
  of a BasebandDataProcessor object.

  Calling Sequence: BasebandDataProcessor()

  Inputs:

    None.

  Outputs:

    None.

**************************************************************************/
BasebandDataProcessor::BasebandDataProcessor(void)
{
  int i;

  // Ensure that we don't have any dangling pointers.
  amModulatorPtr = 0;
  fmModulatorPtr = 0;
  wbFmModulatorPtr = 0;
  ssbModulatorPtr = 0;

  // The static functions will need this.
  mePtr = this;

  // Indicate that the baseband readeris not requested to stop.
  timeTostopReaderThread = false;

  // INdicate that the baseband reader is not running.
  readerRunning = false;

  // Default to no modulation of the signal
  modulatorMode = None;

  // Indicate that the system is idle.
  streamState = Idle;

  // Instatiate a circular buffer object.
  circularBufferPtr = new CircularBuffer(PCM_BLOCK_SIZE*2*32);

  // This will be used when retrieving PCM data from the circular buffer.
  inputBufferPtr = inputBuffer;

  // Initialize weiter lock.
  pthread_mutex_init(&writerLock,0);

  return; 

} // BasebandDataProcessor

/**************************************************************************

  Name: ~BasebandDataProcessor

  Purpose: The purpose of this function is to serve as the destructor 
  of a BasebandDataProcessor object.

  Calling Sequence: ~BasebandDataProcessor()

  Inputs:

    None.

  Outputs:

    None.

**************************************************************************/
BasebandDataProcessor::~BasebandDataProcessor()
{

  // Stop the baseband reader.
  stop();

  // Destroy writer lock.
  pthread_mutex_destroy(&writerLock);

  if (circularBufferPtr != NULL)
  {
    delete circularBufferPtr;
  } // if

  return; 

} // ~BasebandDataProcessor

/**************************************************************************

  Name: setAmModulator

  Purpose: The purpose of this function is to associate an instance of
  an AM modulator object with this object.

  Calling Sequence: setAmModulator(modulatorPtr)

  Inputs:

    modulatorPtr - A pointer to an instance of an AmModulator object.

  Outputs:

    None.

**************************************************************************/
void BasebandDataProcessor::setAmModulator(AmModulator *modulatorPtr)
{

  // Save for future use.
  amModulatorPtr = modulatorPtr;

  return;

} // setAmModulator

/**************************************************************************

  Name: setFmModulator

  Purpose: The purpose of this function is to associate an instance of
  an FM modulator object with this object.

  Calling Sequence: setFmModulator(modulatorPtr)

  Inputs:

    modulatorPtr - A pointer to an instance of an FmModulator object.

  Outputs:

    None.

**************************************************************************/
void BasebandDataProcessor::setFmModulator(FmModulator *modulatorPtr)
{

  // Save for future use.
  fmModulatorPtr = modulatorPtr;

  return;

} // setFmModulator

/**************************************************************************

  Name: setWbFmModulator

  Purpose: The purpose of this function is to associate an instance of
  a wideband FM modulator object with this object.

  Calling Sequence: setWbFmModulator(modulatorPtr)

  Inputs:

    modulatorPtr - A pointer to an instance of a WbFmModulator object.

  Outputs:

    None.

**************************************************************************/
void BasebandDataProcessor::setWbFmModulator(WbFmModulator *modulatorPtr)
{

  // Save for future use.
  wbFmModulatorPtr = modulatorPtr;

  return;

} // setWbFmModulator

/**************************************************************************

  Name: setSsbModulator

  Purpose: The purpose of this function is to associate an instance of
  a SSB modulator object with this object.

  Calling Sequence: setSsbModulator(modulatorPtr)

  Inputs:

    modulatorPtr - A pointer to an instance of a SsbModulator object.

  Outputs:

    None.

**************************************************************************/
void BasebandDataProcessor::setSsbModulator(SsbModulator *modulatorPtr)
{

  // Save for future use.
  ssbModulatorPtr = modulatorPtr;

  return;

} // setSsbModulator

/**************************************************************************

  Name: setModulatorMode

  Purpose: The purpose of this function is to set the modulator mode.
  This mode dictates which modulator should be used when processing
  baseband data samples.

  Calling Sequence: setModulatorMode(mode)

  Inputs:

    mode - The modulator mode.  Valid values are None, Am, and Fm,
    WbFm, Lsb, and Usb.

  Outputs:

    None.

**************************************************************************/
void BasebandDataProcessor::setModulatorMode(modulatorType mode)
{

  // Save for future use.
  this->modulatorMode = mode;

  switch (mode)
  {
    case Lsb:
    {
      // Set to demodulate lower sideband signals.
      ssbModulatorPtr->setLsbModulationMode();
      break;
    } // case

    case Usb:
    {
      // Set to demodulate upper sideband signals.
      ssbModulatorPtr->setUsbModulationMode();
      break;
    } // case

  } // switch

  return;

} // setModulatorMode

/*****************************************************************************

  Name: start

  Purpose: The purpose of this function is to enable the baseband reader
  to process data.

  Calling Sequence: start()

  Inputs:

    None.

  Outputs:

    None.

*****************************************************************************/
void BasebandDataProcessor::start(void)
{

  if (streamState == Idle)
  {
    // Instatiate a TCP server object.
    networkInterfacePtr = new TcpServer(36000,tcpConnectCallback);

    // Indicate that the system is streaming.
    streamState = Running;
  } // if

  return;

} // start

/*****************************************************************************

  Name: stop

  Purpose: The purpose of this function is to disable the baseband reader
  from processing data.

  Calling Sequence: stop()

  Inputs:

    None.

  Outputs:

    None.

*****************************************************************************/
void BasebandDataProcessor::stop(void)
{

  if (streamState == Running)
  {
    // Notify the baseband reader that it is time to exit.
    timeTostopReaderThread = true;

    if (readerRunning)
    {
      // Handle the case where the thread is blocked on a recv() call.
      shutdown(connectSocketDescriptor,SHUT_RDWR);

      // Wait for thread to terminate.
      pthread_join(basebandReaderThread,0);
    } // if

    // Ensure that we're not in a half open condition.
    networkInterfacePtr->peerDisconnected();

    // We no longer need this.
    delete networkInterfacePtr;

    // Indicate that the system is no longer streaming.
    streamState = Idle;
  } // if

  return;

} // stop

/**************************************************************************

  Name: getIqData

  Purpose: The purpose of this function is to provide IQ data to send to
  the radio.

  Calling Sequence: getIqData(bufferPtr,byteCount);

  Inputs:

    bufferPtr - A pointer to IQ data.

    byteCount - The number of bytes contained in the buffer that is
    referenced by bufferPtr.

  Outputs:

    None.

**************************************************************************/
void BasebandDataProcessor::getIqData(int8_t *bufferPtr,int32_t byteCount)
{

  // Fill the buffer with modulated data samples.
  modulateBasebandData(bufferPtr,byteCount);
  
  return;
 
} // getIqData

/**************************************************************************

  Name: modulateBasebandData

  Purpose: The purpose of this function is to provide modulated data to
  the transmit process.  Input data is retrieved from the ring and
  presented to the appropriate modulator.  It is the modulator that fills
  the output buffer with modulated data.

  Calling Sequence: modulateBasebandData(bufferPtr,bufferLengthPtr);

  Inputs:

    bufferPtr - A pointer to modulated data.

    bufferLength - The number of samples to store in the data buffer
    that is referenced by bufferPtr.

  Outputs:

    None.

**************************************************************************/
void BasebandDataProcessor::modulateBasebandData(int8_t *bufferPtr,
                                                 uint32_t bufferLength)
{
  uint32_t count;
  uint32_t outputBufferLength;

  // Retrieve the data.
  count = circularBufferPtr->readData(&inputBufferPtr,1024,0);

  switch (modulatorMode)
  {
    case None:
    {
      // Produce an unmodulated carrier with half of the maximum amplitude.
      memset(bufferPtr,64,bufferLength);
      break;
    } // case

    case Am:
    {
      // Modulate as an AM signal.
      amModulatorPtr->acceptData((int16_t *)inputBuffer,
                                 count/2,
                                 bufferPtr,
                                 &outputBufferLength);
      break;
    } // case

    case Fm:
    {
      // Modulate as an FM signal.
      fmModulatorPtr->acceptData((int16_t *)inputBuffer,
                                 count/2,
                                 bufferPtr,
                                 &outputBufferLength);
      break;
    } // case

    case WbFm:
    {
      // Modulate as a wideband FM signal.
      wbFmModulatorPtr->acceptData((int16_t *)inputBuffer,
                                   count/2,
                                   bufferPtr,
                                   &outputBufferLength);
      break;
    } // case

    case Lsb:
    case Usb:
    {
      // Modulate as a single sideband signal.
      ssbModulatorPtr->acceptData((int16_t *)inputBuffer,
                                  count/2,
                                  bufferPtr,
                                  &outputBufferLength);
      break;
    } // case

    default:
    {
      break;
    } // case
  } // switch

  return;

} // modulateBasebandData

/**************************************************************************

  Name: displayInternalInformation

  Purpose: The purpose of this function is to display internal information
  in the baseband data processor.

  Calling Sequence: displayInternalInformation()

  Inputs:

    None.

  Outputs:

    None.

**************************************************************************/
void BasebandDataProcessor::displayInternalInformation(void)
{
  char *displayBufferPtr;
  char displayBuffer[32768];

  // Reference the buffer.
  displayBufferPtr = displayBuffer;

  nprintf(stderr,"\n--------------------------------------------\n");
  nprintf(stderr,"Baseband Data Processor Internal Information\n");
  nprintf(stderr,"--------------------------------------------\n");

  nprintf(stderr,"Stream State           : ");

  switch (streamState)
  {
    case Idle:
    {
      nprintf(stderr,"Idle\n");
      break;
    } // case

    case Running:
    {
      nprintf(stderr,"Running\n");
      break;
    } // case

    default:
    {
      break;
    } // case
  } // switch

  // Retrieve statistics text, and display it.
  circularBufferPtr->displayInternalInformation(&displayBufferPtr);
  nprintf(stderr,"%s",displayBuffer);

  nprintf(stderr,"Modulator Mode         : ");

  switch (modulatorMode)
  {
    case None:
    {
      nprintf(stderr,"None\n");
      break;
    } // case

    case Am:
    {
      nprintf(stderr,"AM\n");
      break;
    } // case

    case Fm:
    {
      nprintf(stderr,"FM\n");
      break;
    } // case

    case WbFm:
    {
      nprintf(stderr,"WBFM\n");
      break;
    } // case

    case Lsb:
    {
      nprintf(stderr,"LSB\n");
      break;
    } // case

    case Usb:
    {
      nprintf(stderr,"USB\n");
      break;
    } // case

    default:
    {
      break;
    } // case

  } // switch

  return;

} // displayInternalInformation

/*****************************************************************************

  Name: basebandReaderProcedure

  Purpose: The purpose of this function is to handle reading stdin for
  baseband data that is to be modulated.

  Calling Sequence: basebandReaderProcedure(arg)

  Inputs:

    arg - A pointer to an argument.cound: 0


  Outputs:

    None.

*****************************************************************************/
void BasebandDataProcessor::basebandReaderProcedure(void *argPtr)
{
  bool done;
  size_t count;
  uint32_t i;
  uint8_t receiveBuffer[PCM_BLOCK_SIZE*2*8];
  fd_set readFds;
  struct timeval timeout;
  int status;

  fprintf(stderr,"Entering Baseband Reader.\n");

  // Allow this thread to run.
  mePtr->timeTostopReaderThread = false;

  // Indicate that the reader is longer running.
  mePtr->readerRunning = true;

  // Set up dor loop entry.
  done = false;

  while ((!done) && (!mePtr->timeTostopReaderThread))
  {
    // Watch the nettwork file descriptor to see when it has input.
    FD_ZERO(&readFds);
    FD_SET(mePtr->connectSocketDescriptor,&readFds);

    // Wait up to 5 milliseconds.
    timeout.tv_sec = 0;
    timeout.tv_usec = 5000;

    status = select(mePtr->connectSocketDescriptor+1,
                    &readFds,NULL,NULL,&timeout);

    if (status > 0)
    {
      count = recv(mePtr->connectSocketDescriptor,
                   receiveBuffer,
                   PCM_BLOCK_SIZE*2*8,
                   MSG_WAITALL);

      if (count == 0)
      {
        // Link partner terminated the connection.
        mePtr->networkInterfacePtr->peerDisconnected();

        // Bail out of while loop.
        done = true;
      } // if
      else
      {
        // Copy the data to the circular buffer.
        mePtr->circularBufferPtr->writeData(receiveBuffer,count);
      } // else
    } // if
  } // while */

  // Indicate that the reader is no longer running.
  mePtr->readerRunning = false;

  fprintf(stderr,"Exiting Baseband Reader.\n");

  pthread_exit(0);

} // basebandReaderProcedure
