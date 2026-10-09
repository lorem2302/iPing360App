/************************************************************/
/*    NAME:                                               */
/*    ORGN: MIT, Cambridge MA                               */
/*    FILE: Ping360App.h                                          */
/*    DATE: December 29th, 1963                             */
/************************************************************/

#ifndef Ping360App_HEADER
#define Ping360App_HEADER

#include <memory>
#include "MOOS/libMOOS/Thirdparty/AppCasting/AppCastingMOOSApp.h"

#include "ping-device-ping360.h"
#include "ping-parser.h"
#include "ping-message-ping360.h"
#include "abstract-link.h"

class Ping360App : public AppCastingMOOSApp
{
 public:
   Ping360App();
   ~Ping360App();

 protected: // Standard MOOSApp functions to overload  
   bool OnNewMail(MOOSMSG_LIST &NewMail);
   bool Iterate();
   bool OnConnectToServer();
   bool OnStartUp();

 protected: // Standard AppCastingMOOSApp function to overload 
   bool buildReport();

 protected:
   void registerVariables();
   void readAvailable();                       // legge tutti i byte arrivati
   void handleMessage(const ping_message& msg); // 2300 / 2301 -> MOOSDB

 private: // Configuration variables
	 bool m_connected;
	 bool m_udp_mode;
	 std::string m_udp_host;
	 std::string m_udp_port;
	 std::string m_serial_name;
	 int m_serial_baud;
	 std::string m_protocol_version;
	 bool m_new_config;
	 // La porta deve vivere quanto il dispositivo: Ping360 la tiene per
	 // riferimento (PingDevice(PingPort& port) in ping-cpp).
	 std::shared_ptr<AbstractLink> m_port;
	 std::unique_ptr<Ping360> m_device;
	 // Parser dei messaggi in arrivo. 4096 byte come quello interno di
	 // PingDevice: una scansione da 1200 campioni supera i 512 di default.
	 PingParser m_parser{4096};
	 unsigned long m_msg_count{0};               // messaggi 2300/2301 ricevuti
	 bool m_verbose_output; //per il momento non utilizzato
	 //Ping360 m_device;

 private: // State variables
	 std::string m_state;
	 bool m_automode;
	 int m_gain_setting;
	 int m_transmit_duration;
	 int m_sample_period;
	 int m_transmit_freq;
	 int m_num_of_samples;
	 //SET_AUTO_TRANSMIT
	 int m_start_angle;
	 int m_stop_angle;
	 double m_num_steps;
	 int m_delay;
	 //SET_TRANSDUCER
	 int m_angle;
	 int m_transmit;
};

#endif 
