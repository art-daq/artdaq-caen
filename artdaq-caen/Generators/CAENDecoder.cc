//
//  CAENDecoder class converts CAENDigitizer enumerated
//  codes into human readable text   (W.Badgett)
//

#define TRACE_NAME "CAENDecoder"
#include "artdaq/DAQdata/Globals.hh"

#include "CAENDecoder.hh"
#include "CAENException.hh"

#include <ctime>
#include <iostream>
#include <sstream>

// Following function is not thread safe

const char* artdaqcaen::CAENDecoder::zeit(char delimiter)
{
	time_t      t    = std::time(nullptr);
	struct tm*  hora = nullptr;
	static char heure[20];   // NOLINT
	char        format[20];  // NOLINT

	sprintf(format, "%%Y.%%m.%%d-%%H%c%%M%c%%S", delimiter, delimiter);
	std::time(&t);
	hora = std::localtime(&t);
	std::strftime(heure, sizeof(heure), format, hora);
	return ((char*)heure);  // NOLINT
}

void artdaqcaen::CAENDecoder::commError(CAENComm_ErrorCode retcod, const std::string label)
{
	if(retcod != CAENComm_Success)
	{
		char buffer[256];  // NOLINT
		CAENComm_DecodeError(retcod, buffer);
		TLOG_ERROR("CAENDecoder") << zeit() << " " << label << " error: " << buffer << TLOG_ENDL;
	}
}

void artdaqcaen::CAENDecoder::vmeError(CVErrorCodes retcod, const std::string label)
{
	if(retcod != cvSuccess)
	{
		char buffer[256];  // NOLINT
		CAENComm_DecodeError(retcod, buffer);
		TLOG_ERROR("CAENDecoder") << zeit() << " " << label << " error: " << buffer << TLOG_ENDL;
	}
}

void artdaqcaen::CAENDecoder::checkError(CAEN_DGTZ_ErrorCode err, const std::string label, uint32_t boardId)
{
	if(err != CAEN_DGTZ_Success)
	{
		std::stringstream         text;
		artdaqcaen::CAENException e(err, label, boardId);
		TLOG_ERROR("CAENDecoder") << zeit() << " " << e.what() << " [" << err << "]" << TLOG_ENDL;
		throw(e);
	}
}
