#define S_FUNCTION_LEVEL 2
#define S_FUNCTION_NAME  sfun_openbci
#define MATLAB_MEX_FILE

#include <windows.h>
#include <string>
#include <stdexcept>
#include <limits>

#include "simstruc.h"
#include "OpenBCIReader.h"


//  PWork layout
#define STATE_IDX 0

static OpenBCIReader* getReader(SimStruct* S)
{
    return static_cast<OpenBCIReader*>(ssGetPWorkValue(S, STATE_IDX));
}


// ===============================  S-Function callbacks ===========================

 /* mdlInitializeSizes ------------------------------------------------------- */
static void mdlInitializeSizes(SimStruct* S)
{
    ssSetNumSFcnParams(S, 1);                         // P1 = COM port string
    if (ssGetNumSFcnParams(S) != ssGetSFcnParamsCount(S))
        return;

    ssSetSFcnParamTunable(S, 0, SS_PRM_NOT_TUNABLE);

    if (!ssSetNumInputPorts(S, 0))  return;
    if (!ssSetNumOutputPorts(S, 1)) return;

    ssSetOutputPortWidth(S, 0, OpenBCIReader::NUM_CHANNELS);
    ssSetOutputPortDataType(S, 0, SS_DOUBLE);
    ssSetOutputPortSampleTime(S, 0, INHERITED_SAMPLE_TIME);
    ssSetOutputPortOffsetTime(S, 0, 0.0);

    ssSetNumPWork(S, 1);          // PWork[0] = OpenBCIReader*
    ssSetNumSampleTimes(S, 1);

    ssSetOptions(S,
        SS_OPTION_WORKS_WITH_CODE_REUSE |
        SS_OPTION_EXCEPTION_FREE_CODE);
}

/* mdlInitializeSampleTimes ------------------------------------------------- */
static void mdlInitializeSampleTimes(SimStruct* S)
{
    ssSetSampleTime(S, 0, INHERITED_SAMPLE_TIME);
    ssSetOffsetTime(S, 0, 0.0);
    ssSetModelReferenceSampleTimeDefaultInheritance(S);
}

/* mdlStart ----------------------------------------------------------------- */
#define MDL_START
static void mdlStart(SimStruct* S)
{
    const mxArray* portParam = ssGetSFcnParam(S, 0);
    if (!mxIsChar(portParam))
    {
        ssSetErrorStatus(S, "Parameter 1 must be a string, e.g. 'COM3'.");
        return;
    }

    char portBuf[64]{};
    mxGetString(portParam, portBuf, sizeof(portBuf));

    OpenBCIReader* reader = nullptr;
    try
    {
        reader = new OpenBCIReader(std::string(portBuf));
        reader->startStreaming();
        ssSetPWorkValue(S, STATE_IDX, reader);
    }
    catch (const std::exception& ex)
    {
        delete reader;   // safe even if null; destructor closes handle
        ssSetErrorStatus(S, ex.what());
    }
}

/* mdlOutputs --------------------------------------------------------------- */
static void mdlOutputs(SimStruct* S, int_T /*tid*/)
{
    OpenBCIReader* reader = getReader(S);
    if (!reader) return;

    real_T* y = ssGetOutputPortRealSignal(S, 0);

    if (!reader->readData(y))
    {
        // Fill with NaN so downstream blocks can detect dropouts
        for (int ch = 0; ch < OpenBCIReader::NUM_CHANNELS; ++ch)
            y[ch] = std::numeric_limits<real_T>::quiet_NaN();
    }
}

/* mdlTerminate ------------------------------------------------------------- */
static void mdlTerminate(SimStruct* S)
{
    OpenBCIReader* reader = getReader(S);
    if (!reader) return;

    reader->stopStreaming();
    delete reader;                          // destructor closes the COM handle
    ssSetPWorkValue(S, STATE_IDX, nullptr);
}

/* ── Required MEX trailer ─────────────────────────────────────────────────── */
#ifdef  MATLAB_MEX_FILE
#include "simulink.c"
#else
#include "cg_sfun.h"
#endif