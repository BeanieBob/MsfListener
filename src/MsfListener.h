/**
 * @file MsfListener.h
 * @author Tony Brophy
 * @brief Header file for the MsfListener class which reads the MSF data packet
 * 
 */
#pragma once
#include "Arduino.h"
#include "MsfListenerTypes.h"
#include "MsfDataPacket.h"

/**
 * @brief The MsfListener class implements MSF decoding for the 60 kHz radio transmission from Anthorn, UK
 * 
 * @note Features include filtering, status monitoring and multiple result formats
 * 
 */
class MsfListener
{
  public:

    /**
     * @brief Msf Listener constructor
     * 
     * @param signalPin Defines which pin is the source of the demodulated time signal
     * @param inverted Should be set to true if the input is inverted (i.e If timing pulses are logic low)
     */
    MsfListener(uint8_t signalPin, bool inverted=false);

    /**
     * @brief Sets the Enable Pin if required. When set, the specified pin can be connected to the enable
     * pin of the MSF signal source. This pin will then be activated only when data is being sought.     * 
     * 
     * @param enablePin Defines which pin is used to output the enable signal
     * @param inverted Should be set to true if enable needs to be logic low when active
     */
    void setEnablePin(uint8_t enablePin, bool inverted=false);

    /**
     * @brief Sets the Monitor Pin if required. When set, the specified pin can be used to monitor
     * the MSF time signal after the filter stage
     * 
     * @param monitorPin Defines which pin is used to output the filtered signal
     */
    void setMonitorPin(uint8_t monitorPin);    

    /**
     * @brief Sets the Sync Pin if required. When set, the specified pin can be used to output a brief
     * pulse at the moment the minute marker is detected following a successful packet grab 
     * 
     * @param syncPin Defines which pin is used to output the sync pulse
     * @note This can be used to maximise to-the-second accuracy
     */
    void setSyncPin(uint8_t syncPin);

    /**
     * @brief Attempt to grab and decode the latest time signal data. Synchronous and 
     * asynchronous operation is supported.
     * 
     * @param maxAttempts Sets the maximum number of attempts to obtain valid time data.
     * If set to zero, the number of attempts is not limited.
     * @param successCallback Optionally the data grab can be made to operate asynchronously when this 
     * callback is specified. When specified, the call to grab() will be returned immediately. The callback
     * is subsequently invoked following the first successful data grab or after the last failed attempt.
     * The success argument is set to reflect the success or otherwise of the acquisition.
     * @return True in both synchronous and asynchronous mode if this method is called within thirty seconds of
     * a previously successful call to grab(). Also True following a successful grab in sychronous mode
     * (i.e. successCallback not specified).
     * False if called in asynchonous mode later than the aforementioned validity period, or if all attempts
     * failed when in synchronous mode of operation.
     * @note 1 IMPORTANT: If the callback is defined it must be short and simple to avoid issues with interrupts. 
     * The recommendation is to have the callback set global flags which are read and acted upon in the main loop.
     * @note 2 No data acquisition is initiated while the most recent acquisition is still deemed to be valid. This
     * validity period is set at thirty seconds
     * 
     */
    bool grab(uint8_t maxAttempts=1, SuccessCallback successCallback=nullptr);

    /**
     * @brief Gets the most recently acquired data from MSF.
     * 
     * @return MsfData 
     * @note The returned MsfData struct can be checked for validity via the isValid flag. Data is considered
     * valid only for the first thirty seconds following data acquisition. Any later calls to getData() will 
     * return false for isValid
     */
    MsfData getData();

    /**
     * @brief Gets the Time Info object for the current time data as supported in standard C library
     * 
     * @return tm 
     */
    tm getTimeInfo();

    /**
     * @brief Gets the Epoch Timestamp for the current time data
     * 
     * @return time_t
     * @note This is always UTC 
     */
    time_t getEpochTimestamp();

    /**
     * @brief Gets the Attempt Count after the latest data grab
     * 
     * @return uint16_t 
     */
    uint16_t getAttemptNumber();

    /**
     * @brief Tells the Listener to disable the MSF source and stop reading from it
     * 
     */
    void stopListening();

    /**
     * @brief Gets the cleaned up MSF demodulated signal after the filter stage
     * 
     * @return True when logic high (during a pulse), False when logic low.
     */
    bool getCleanedSignal();

    /**
     * @brief Gets the Sync Status
     * 
     * @return True if the Listener is actively collating MSF data having successfully synced with the minute marker.
     * False if the minute marker has not yet been detected, or if there has been a packet error since the last 
     * successful sync
     */
    bool getTrackingStatus();

    /**
     * @brief System plumbing to control operation of the timing interupt required for signal sampling
     * 
     * @note For internal operation only. Do not call this method from the main application 
     */
    static void __tickAt1KHz();    

  private: 
    static MsfListener* _instance;    
    void takeSample();
    void startListening();    

    MsfDataPacket _msfDataPacket;

    // Input & Output pins
    uint8_t _signalPin;
    bool _invertedSignal = false;

    uint8_t _enablePin;
    bool _invertedEnable = false;
    bool _enablePinSet = false;

    uint8_t _monitorPin;
    bool _monitorPinSet = false;

    uint8_t _syncPin;
    bool _syncPinSet = false;

    uint16_t _maxAttempts;
    volatile uint16_t _attemptNumber;
    volatile ListeningState _currentState = StateDisabled;
    SuccessCallback _successCallback;
    volatile bool _packetSynced = false;
    uint16_t _pulseDuration = 0; // Measures time in milliseconds
    uint8_t _secondIndex = 0;  // Tracks the current second (0-59)
    uint16_t _validityCountdown;
    int8_t _weightedSignal = 0;
    volatile uint8_t _filteredSignal;
    bool _packetErrorDetected;
    bool _packetReady;

    // Decoded Time Packet Buffer
    bool _bit_A_buffer[60];
    bool _bit_B_buffer[60];

    void setupIO();

#if defined(__AVR_ATmega328P__) || defined(__AVR_ATmega2560__)
    void setupAVR();
#endif

#if defined(ESP32)
    void setupESP32();
#endif

#if defined(CORE_TEENSY)
    void setupTeensy();
#endif

};