/************************************************************/
/*    NAME:                                               */
/*    ORGN: MIT, Cambridge MA                               */
/*    FILE: Ping360App.cpp                                        */
/*    DATE: December 29th, 1963                             */
/************************************************************/

#include <iterator>
#include "MBUtils.h"
#include "ACTable.h"
#include "Ping360App.h"

#include "ping-device-ping360.h"
#include <sstream>
#include <iostream>
#include "abstract-link.h"


using namespace std;

//---------------------------------------------------------
// Constructor()

Ping360App::Ping360App()
{
    //connessione al sonar
    m_connected = false;
    m_udp_mode = false;
    m_udp_host = "127.0.0.1";
    m_udp_port = "14540";
    m_serial_name = "/dev/ttyUSB0";
    m_serial_baud = 115200;
    m_protocol_version = "v1.1.0";
    //sonar settings
    m_state = "off";
    m_automode = false; //if m_auto == true, set_auto_transmit enabled
    m_gain_setting = 1;
    m_transmit_duration = 500;
    m_sample_period = 80;
    m_transmit_freq = 750;
    m_num_of_samples = 200;
    //sonar settings - SET_AUTO_TRANSMIT
    m_start_angle = 0; //in gradianti
    m_stop_angle = 399; //in gradianti
    m_num_steps = 9.0;
    m_delay = 0;
    //sonar settings - SET_TRANSDUCER
    m_angle = 0; //in gradianti
    m_transmit = 1;

    m_new_config = false; //diventa true quando almeno uno dei parametri di configurazione del sonar cambia
}

//---------------------------------------------------------
// Destructor

Ping360App::~Ping360App()
{
}

//---------------------------------------------------------
// Procedure: OnNewMail()

bool Ping360App::OnNewMail(MOOSMSG_LIST &NewMail)
{
  AppCastingMOOSApp::OnNewMail(NewMail);

  MOOSMSG_LIST::iterator p;
  for(p=NewMail.begin(); p!=NewMail.end(); p++) {
    CMOOSMsg &msg = *p;
    string key    = msg.GetKey();
    m_new_config = true;

#if 0 // Keep these around just for template
    string comm  = msg.GetCommunity();
    double dval  = msg.GetDouble();
    string sval  = msg.GetString(); 
    string msrc  = msg.GetSource();
    double mtime = msg.GetTime();
    bool   mdbl  = msg.IsDouble();
    bool   mstr  = msg.IsString();
#endif

    if (key == "PING360_ACTIVE")
        m_state = msg.GetString(); //comando per attivare il ping360
    else if (key == "AUTO_MODE") {
        string str = msg.GetString();
        if (str == "true" || str == "ON")
            m_automode = true;
        else if (str == "false" || str == "OFF")
            m_automode = false;
    }
    else if (key == "GAIN_SETTING")
        m_gain_setting = static_cast<uint8_t>(msg.GetDouble());
    else if (key == "TRANSMIT_DURATION")
        m_transmit_duration = static_cast<uint8_t>(msg.GetDouble());
    else if (key == "SAMPLE_PERIOD")
        m_sample_period = static_cast<uint8_t>(msg.GetDouble());
    else if (key == "TRANSMIT_FREQUENCY")
        m_transmit_freq = static_cast<uint8_t>(msg.GetDouble());
    else if (key == "NUMBER_OF_SAMPLES")
        m_num_of_samples = static_cast<uint8_t>(msg.GetDouble());
    //SET_AUTO_TRANSMIT
    else if (key == "START_ANGLE")
        m_start_angle = static_cast<uint8_t>(msg.GetDouble());
    else if (key == "STOP_ANGLE")
        m_stop_angle = static_cast<uint8_t>(msg.GetDouble());
    else if (key == "NUM_STEPS")
        m_num_steps = static_cast<uint8_t>(msg.GetDouble());
    else if (key == "DELAY")
        m_delay = static_cast<uint8_t>(msg.GetDouble());
    //SET_TRANSDUCER
    else if (key == "ANGLE")
        m_angle = static_cast<uint8_t>(msg.GetDouble());
    else if (key == "TRANSMIT")
        m_transmit = static_cast<uint8_t>(msg.GetDouble());

    else if (key != "APPCAST_REQ") // handled by AppCastingMOOSApp
        reportRunWarning("Unhandled Mail: " + key);
  }

  //pensare ad un modo per gestire il caso in cui viene modificato un parametro relativo ad una funzione mentre in quel momento si sta utilizzando l'altra (ad es. modifico TRANSMIT
  //ma in realtà è attiva SET_AUTO_TRANSMIT)
	
   return(true);
}

//---------------------------------------------------------
// Procedure: OnConnectToServer()

bool Ping360App::OnConnectToServer()
{
   registerVariables();
   return(true);
}

//---------------------------------------------------------
// Procedure: Iterate()
//            happens AppTick times per second

bool Ping360App::Iterate()
{
  AppCastingMOOSApp::Iterate();
  // Do your thing here!
  uint8_t mode = 1;
  uint8_t reserved = 0;
  if (m_automode == true && m_new_config == true && m_state == "on") {
      m_device->set_auto_transmit(mode,
          m_gain_setting,
          m_transmit_duration,
          m_sample_period,
          m_transmit_freq,
          m_num_of_samples,
          m_start_angle,//in gradianti
          m_stop_angle, //in gradianti
          m_num_steps,
          m_delay);
  }
  else if (m_automode == false && m_new_config == true && m_state == "on") {
      m_device->set_transducer(mode,
          m_gain_setting,
          m_angle, //in gradianti
          m_transmit_duration,
          m_sample_period,
          m_transmit_freq,
          m_num_of_samples,
          m_transmit,
          reserved);
  }
  else if (m_state == "off") {
      AppCastingMOOSApp::PostReport();
      return(true);
  }

  m_new_config = false;

  //read, se il messaggio ha id = 2300 allora il payload è fatto in un certo modo ed è possibile estrarre varie info
  // (vedi https://docs.bluerobotics.com/ping-protocol/pingmessage-ping360/#2300-device_data)
  ping_message* msg_ptr = m_device->read();
  if (msg_ptr == nullptr) {
      AppCastingMOOSApp::PostReport();
      return(true);
  }

  int msg_id = static_cast<int>(msg_ptr->message_id());
  //uint8_t* mess_data = msg_ptr->message_data();
  uint8_t* pload_data = msg_ptr->payload_data();

  if (msg_id == 2300) { //dovrebbe funzionare anche senza conversione tra uint16_t e int
      int angle = static_cast<int>(pload_data[2]); //in gradianti
      int sample_period = static_cast<int>(pload_data[6]);
      int num_of_samples = static_cast<int>(pload_data[10]);
      int data_length = static_cast<int>(pload_data[12]);
      uint8_t* data_array = pload_data + 14;
      //creazione di una stringa dall'array
      stringstream ss;
      for (int i = 0; i < data_length; i++) { //i indice relativo al nuovo puntatore
          if (i != 0) ss << ",";
          ss << static_cast<int>(data_array[i]);
      }
      string data = ss.str();

      Notify("PING360_ANGLE", angle);
      Notify("PING360_SAMPLE_PERIOD", sample_period);
      Notify("PING360_NUM_OF_SAMPLES", num_of_samples);
      Notify("PING360_DATA", data);
  }
  else if (msg_id == 2301) {
      int angle = static_cast<int>(pload_data[2]);
      int sample_period = static_cast<int>(pload_data[6]);
      int start_angle = static_cast<int>(pload_data[10]);
      int stop_angle = static_cast<int>(pload_data[12]);
      int num_of_samples = static_cast<int>(pload_data[16]);
      int data_length = static_cast<int>(pload_data[18]);
      uint8_t* data_array = pload_data + 20;

      stringstream ss;
      for (int i = 0; i < data_length; i++) {
          if (i != 0) ss << ",";
          ss << static_cast<int>(data_array[i]);
      }
      string data = ss.str();

      Notify("PING360_ANGLE", angle);
      Notify("PING360_SAMPLE_PERIOD", sample_period);
      Notify("PING360_START_ANGLE", start_angle);
      Notify("PING360_STOP_ANGLE", stop_angle);
      Notify("PING360_NUM_OF_SAMPLES", num_of_samples);
      Notify("PING360_DATA", data);
  }


  AppCastingMOOSApp::PostReport();
  return(true);
}

//---------------------------------------------------------
// Procedure: OnStartUp()
//            happens before connection is open

bool Ping360App::OnStartUp()
{
  AppCastingMOOSApp::OnStartUp();

  STRING_LIST sParams;
  m_MissionReader.EnableVerbatimQuoting(false);
  if(!m_MissionReader.GetConfiguration(GetAppName(), sParams))
    reportConfigWarning("No config block found for " + GetAppName());

  STRING_LIST::iterator p;
  for (p = sParams.begin(); p != sParams.end(); p++) {
      string orig = *p;
      string param = stripBlankEnds(toupper(biteString(*p, '=')));
      string value = stripBlankEnds(*p);
      double dval = atof(value.c_str());
      bool bval = (strcasecmp(value.c_str(), "TRUE") == 0 || dval != 0); //strcasecmp confronta due stringhe ingorando maiuscole o minuscole e restituendo 0 se uguali

      bool handled = false;
      if (param == "UDP_MODE") {
          m_udp_mode = bval;
          handled = true;
      }
      else if (param == "UDP_HOST") {
          m_udp_host = value;
          handled = true;
      }
      else if (param == "UDP_PORT") {
          m_udp_port = value;
          handled = true;
      }
      else if (param == "SERIAL_NAME") {
          m_serial_name = value;
          handled = true;
      }
      else if (param == "SERIAL_BAUD") {
          m_serial_baud = dval; //conversione automatica double -> int
          handled = true;
      }

      else if (param == "VERBOSE_OUTPUT") { //per il momento non utilizzato
          value = toupper(value);
          handled = true;
          if (value == "ON" || value == "TRUE") {
              m_verbose_output = true;
          }
          else if (value == "OFF" || value == "FALSE") {
              m_verbose_output = false;
          }
      }

      if (!handled)
          reportUnhandledConfigWarning(orig);

  }

  shared_ptr<AbstractLink> port; //dichiarare prima di assegnare in if-else

  // Apri la porta, UDP o seriale USB?
  if (m_udp_mode)
      port = AbstractLink::openUrl("udp:" + m_udp_host + ":" + m_udp_port); //auto: std::shared_ptr<AbstarctLink>; openUrl: metodo statico della classe AbstractLink, può essere chiamato non su un oggetto della classe
  else
      port = AbstractLink::openUrl("serial:" + m_serial_name + ":" + to_string(m_serial_baud)); //modalità USB

  if (!port) {
      std::cerr << "Errore: impossibile aprire la porta seriale" << std::endl; //RIVEDI OUTPUT
      return false;
  }
  std::cout << "Porta seriale aperta" << std::endl; //RIVEDI OUTPUT

  m_device = new Ping360(*port);
  //m_device = std::make_unique<Ping360>(new Ping360(*port)); //creazione di un puntatore all'oggetto della classe 'Ping360'

  if (m_device->initialize()) {
      m_connected = true;
      m_protocol_version = "v" + to_string(m_device->protocol_version.version_major) + "." + to_string(m_device->protocol_version.version_minor) + "." + to_string(m_device->protocol_version.version_patch);
      Notify("PING360_CONNECTED", m_connected);
  }
  else {
      std::cout << "Errore nel collegamento" << std::endl; //RIVEDI OUTPUT
      Notify("PING360_CONNECTED", m_connected);
      return false;
  }
  
  registerVariables();	
  return(true);
}

//---------------------------------------------------------
// Procedure: registerVariables()

void Ping360App::registerVariables()
{
  AppCastingMOOSApp::RegisterVariables();

  //rivedere le frequenze di ricezione dei messaggi
  Register("PING360_ACTIVE", 0);  //messaggi da 'ascoltare' sul MOOSDB
  Register("AUTO_MODE", 0);
  Register("GAIN_SETTING", 0);
  Register("TRANSMIT_DURATION", 0);
  Register("SAMPLE_PERIOD", 0);
  Register("TRANSMIT_FREQUENCY", 0);
  Register("NUMBER_OF_SAMPLES", 0);
  //SET_AUTO_TRANSMIT
  Register("START_ANGLE", 0);
  Register("STOP_ANGLE", 0);
  Register("NUM_STEPS", 0);
  Register("DELAY", 0);
  //SET_TRANSDUCER
  Register("ANGLE", 0);
  Register("TRANSMIT", 0);
}


//------------------------------------------------------------
// Procedure: buildReport()

bool Ping360App::buildReport() 
{
  m_msgs << "============================================" << endl;
  m_msgs << "File:                                       " << endl;
  m_msgs << "============================================" << endl;

  ACTable actab(4);
  actab << "Alpha | Bravo | Charlie | Delta";
  actab.addHeaderLines();
  actab << "one" << "two" << "three" << "four";
  m_msgs << actab.getFormattedString();

  return(true);
}




