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
    m_verbose_output = false;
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
    // I parametri del sonar sono interi fino a 16 bit (per esempio
    // TRANSMIT_DURATION 500, TRANSMIT_FREQUENCY 750, STOP_ANGLE 399): niente
    // cast a uint8_t, che li troncherebbe a 0..255.
    int ival = static_cast<int>(msg.GetDouble());
    bool config = true;   // il messaggio cambia la configurazione del sonar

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
        m_gain_setting = ival;
    else if (key == "TRANSMIT_DURATION")
        m_transmit_duration = ival;
    else if (key == "SAMPLE_PERIOD")
        m_sample_period = ival;
    else if (key == "TRANSMIT_FREQUENCY")
        m_transmit_freq = ival;
    else if (key == "NUMBER_OF_SAMPLES")
        m_num_of_samples = ival;
    //SET_AUTO_TRANSMIT
    else if (key == "START_ANGLE")
        m_start_angle = ival;
    else if (key == "STOP_ANGLE")
        m_stop_angle = ival;
    else if (key == "NUM_STEPS")
        m_num_steps = ival;
    else if (key == "DELAY")
        m_delay = ival;
    //SET_TRANSDUCER
    else if (key == "ANGLE")
        m_angle = ival;
    else if (key == "TRANSMIT")
        m_transmit = ival;
    else
        config = false;

    if (config)
        m_new_config = true;
    if (!config && (key != "APPCAST_REQ")) // handled by AppCastingMOOSApp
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
  if (!m_device) {          // OnStartUp non e' riuscito ad aprire il sonar
      AppCastingMOOSApp::PostReport();
      return(true);
  }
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

  // Lettura di tutti i byte arrivati dall'ultimo ciclo (vedi readAvailable).
  readAvailable();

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

  // Apri la porta, UDP o seriale USB? La porta e' un membro (m_port): il
  // Ping360 la tiene per riferimento, quindi deve restare viva finche'
  // esiste il dispositivo. Con una variabile locale veniva distrutta alla
  // fine di OnStartUp.
  if (m_udp_mode)
      m_port = AbstractLink::openUrl("udp:" + m_udp_host + ":" + m_udp_port); //openUrl: metodo statico della classe AbstractLink
  else
      m_port = AbstractLink::openUrl("serial:" + m_serial_name + ":" + to_string(m_serial_baud)); //modalità USB

  if (!m_port) {
      std::cerr << "Errore: impossibile aprire la porta seriale" << std::endl; //RIVEDI OUTPUT
      return false;
  }
  std::cout << "Porta seriale aperta" << std::endl; //RIVEDI OUTPUT

  m_device = std::make_unique<Ping360>(*m_port);

  if (m_device->initialize()) {
      m_connected = true;
      m_protocol_version = "v" + to_string(m_device->protocol_version.version_major) + "." + to_string(m_device->protocol_version.version_minor) + "." + to_string(m_device->protocol_version.version_patch);
      Notify("PING360_CONNECTED", m_connected);
  }
  else {
      std::cout << "Errore nel collegamento" << std::endl; //RIVEDI OUTPUT
      Notify("PING360_CONNECTED", m_connected);
      m_device.reset();
      return false;
  }
  
  registerVariables();	
  return(true);
}

//---------------------------------------------------------
// Procedure: readAvailable()
//   PingDevice::read() di ping-cpp legge UN byte per chiamata e restituisce
//   un messaggio solo quando il parser lo ha completato: chiamandolo una
//   volta per Iterate (4 Hz) arrivavano 4 byte al secondo, mentre una
//   scansione e' lunga centinaia di byte. Qui si leggono a blocchi tutti i
//   byte gia' ricevuti (la porta non blocca: restituisce 0 se il buffer e'
//   vuoto) e li si passa al parser.

void Ping360App::readAvailable()
{
  uint8_t buf[1024];
  const long max_bytes = 1000000;   // protezione: al massimo ~1 MB per ciclo
  long total = 0;
  int n = 0;
  while ((n = m_port->read(buf, sizeof(buf))) > 0) {
      for (int i = 0; i < n; i++) {
          if (m_parser.parseByte(buf[i]) == PingParser::State::NEW_MESSAGE)
              handleMessage(m_parser.rxMessage);
      }
      total += n;
      if (total >= max_bytes)
          break;
  }
}

//---------------------------------------------------------
// Procedure: handleMessage()
//   Campi letti con le classi generate da ping-cpp (ping-message-ping360.h):
//   angle, sample_period, number_of_samples, data_length sono interi a 16
//   bit; letti come singolo byte (pload_data[2], ...) si perdeva il byte
//   alto (per esempio angolo 300 gradianti -> 44).

void Ping360App::handleMessage(const ping_message& msg)
{
  int msg_id = static_cast<int>(msg.message_id());
  if (msg_id == 2300) {          // device_data (set_transducer)
      ping360_device_data d(msg);
      stringstream ss;
      for (int i = 0; i < d.data_length(); i++) {
          if (i != 0) ss << ",";
          ss << static_cast<int>(d.data()[i]);
      }
      Notify("PING360_ANGLE", d.angle());
      Notify("PING360_SAMPLE_PERIOD", d.sample_period());
      Notify("PING360_NUM_OF_SAMPLES", d.number_of_samples());
      Notify("PING360_DATA", ss.str());
      m_msg_count++;
  }
  else if (msg_id == 2301) {     // auto_device_data (set_auto_transmit)
      ping360_auto_device_data d(msg);
      stringstream ss;
      for (int i = 0; i < d.data_length(); i++) {
          if (i != 0) ss << ",";
          ss << static_cast<int>(d.data()[i]);
      }
      Notify("PING360_ANGLE", d.angle());
      Notify("PING360_SAMPLE_PERIOD", d.sample_period());
      Notify("PING360_START_ANGLE", d.start_angle());
      Notify("PING360_STOP_ANGLE", d.stop_angle());
      Notify("PING360_NUM_OF_SAMPLES", d.number_of_samples());
      Notify("PING360_DATA", ss.str());
      m_msg_count++;
  }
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




