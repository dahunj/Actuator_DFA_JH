// Handler.cpp : 구현 파일입니다.
//
#include "stdafx.h"
#include "MesAgent.h"
#include "Handler.h"

#include "Common.h"
#include "LogFile.h"
#include "MesAgentDlg.h"
#include "Host.h"

IMPLEMENT_DYNAMIC(CHandler, CWnd)

CHandler g_objHandler;

// CHandler

CHandler::CHandler()
{
	m_bConnected = FALSE;
	m_strRecvCmd = "";
}

CHandler::~CHandler()
{
}

BEGIN_MESSAGE_MAP(CHandler, CWnd)
	ON_MESSAGE(UM_SERVER_ACCEPT, OnServerAccept)
	ON_MESSAGE(UM_SERVER_REMOVE, OnServerRemove)
	ON_MESSAGE(UM_SERVER_RECEIVE, OnServerReceive)
END_MESSAGE_MAP()

// CHandler 메시지 처리기입니다.

void CHandler::Initialize()
{
	m_bConnected = FALSE;
	m_nClientIdx = 0;
	m_Server.Listen_Socket(HANDLER_PORT, this);
}

void CHandler::Terminate()
{
	m_bConnected = FALSE;
	m_Server.Close_Socket();
	if (g_objHost.Is_Connected()) g_objHost.Set_S6F11_ControlState(2);	//1:Online, 2:Offline
}

/////////////////////////////////////////////////////////////////////////////

LRESULT CHandler::OnServerAccept(WPARAM wClientIdx, LPARAM lServerPort)
{
	int nClient = (int)wClientIdx;
	int nServerPort = (int)lServerPort;

	CString strIP = "";
	UINT nPort = 0;
	if (!m_Server.Get_ClientInfo(nClient, strIP, nPort)) return 0;
	m_nClientIdx = nClient;

	CString strLog = "Handler Connected.";
	g_objLogFile.Save_HandlerLog(strLog);

	CMesAgentDlg *pMainDlg = (CMesAgentDlg*)AfxGetMainWnd();
	pMainDlg->Set_HandlerConnect(TRUE);

	m_bConnected = TRUE;

	if (g_objHost.Is_Connected()) g_objHost.Set_S6F11_ControlState(1);	//1:Online, 2:Offline

	return 0;
}

LRESULT CHandler::OnServerRemove(WPARAM wClientIdx, LPARAM lServerPort)
{
	m_bConnected = FALSE;

	CString strLog = "Handler Disconnected.";
	g_objLogFile.Save_HandlerLog(strLog);

	CMesAgentDlg *pMainDlg = (CMesAgentDlg*)AfxGetMainWnd();
	pMainDlg->Set_HandlerConnect(FALSE);

	if (g_objHost.Is_Connected()) g_objHost.Set_S6F11_ControlState(2);	//1:Online, 2:Offline

	return 0;
}

LRESULT CHandler::OnServerReceive(WPARAM wClientIdx, LPARAM lServerPort)
{
	int nClient = (int)wClientIdx;
	int nServerPort = (int)lServerPort;

	CString strIP = "";
	UINT nPort = 0;
	if (!m_Server.Get_ClientInfo(nClient, strIP, nPort)) return 0;

	BYTE byRecv[1025] = { 0 };	// Buffer 1024 -> Last 0x00
	int nLen = m_Server.Read_Socket(nClient, byRecv);

	CString strRecvSocket, strLog;
	strRecvSocket.Format("%s", byRecv);
	m_strRecvCmd += strRecvSocket;

	CMesAgentDlg *pMainDlg = (CMesAgentDlg*)AfxGetMainWnd();
	while (!m_strRecvCmd.IsEmpty()) {
		int nStart = m_strRecvCmd.Find("@");
		int nEnd = m_strRecvCmd.Find("\n");

		if (nEnd < 0) break;	// 버퍼에 들어오는 중...

		if (nStart < 0 || nStart > nEnd) {
			strLog.Format("[OnServerReceive] <<Error>> - Start(%d), End(%d).\n%s", nStart, nEnd, m_strRecvCmd);
			g_objLogFile.Save_HandlerLog(strLog);
			m_strRecvCmd.Delete(0, nEnd + 1);	// 쓰레기값이 채워져 있어서...
			continue;
		}

		CString strRecv = m_strRecvCmd.Mid(nStart + 1, nEnd - nStart - 1);
		m_strRecvCmd.Delete(0, nEnd + 1);

		// Handler Log //////////////////////////////////////////////////////////////
		strLog.Format("[<-] %s", strRecv);
		g_objLogFile.Save_HandlerLog(strLog);

		pMainDlg->Set_HandlerMsg(strLog);

		char chSep = ',';
		CString strCmd, strOp;

		AfxExtractSubString(strCmd, strRecv, 0, chSep);
		AfxExtractSubString(strOp, strRecv, 1, chSep);

		CString strArg[15];
		for (int i = 0; i < 11; i++) AfxExtractSubString(strArg[i], strRecv, i + 2, chSep);

		if (strCmd == "OPER") {
			if (strOp == "UPDATE") Get_OperUpdate(strArg[0]);

		} else if (strCmd == "EQUIP") {
			if (strOp == "STATE") Get_EquipState(strArg[0], strArg[1]);

		} else if (strCmd == "ERROR") {
			if (strOp == "UPDATE") Get_ErrorUpdate(strArg[0], strArg[1], strArg[2]);

		} else if (strCmd == "CONTROL") {
			if (strOp == "STATE") Get_ControlState(strArg[0], strArg[1]);

		} else if (strCmd == "LOT") {
			if (strOp == "START")	Get_LotStart(strArg[0], strArg[1], strArg[2], strArg[3], strArg[4]);
			if (strOp == "ABORT")	Get_LotAbort(strArg[0]);
			if (strOp == "END")		Get_LotEnd(strArg[0], strArg[1], strArg[2], strArg[3], strArg[4], strArg[5], strArg[6]);

		} else if (strCmd == "CM") {
			if (strOp == "REQUEST")	Get_CmRequest(strArg[0], strArg[1]);
			if (strOp == "END")		Get_CmEnd(strArg[0], strArg[1], strArg[2], strArg[3], strArg[4], strArg[5], strArg[6], strArg[7], strArg[8], strArg[9]);

		} else if (strCmd == "RECIPE") {
			if (strOp == "REQUEST")	Get_RecipeList(strRecv);

		} else if (strCmd == "IDLE") {
			if (strOp == "REPORT") 	Get_IdleReport(strArg[0], strArg[1], strArg[2], strArg[3], strArg[4], strArg[5]);

		} else if (strCmd == "TERMINAL") {
			if (strOp == "MSG") 	Get_TerminalOK();

		} else if (strCmd == "MGZ") {
			if (strOp == "ID")		Get_MGZIdReport(strArg[0], strArg[1]);
			if (strOp == "REMOVE")	Get_MGZIdRemove(strArg[0], strArg[1], strArg[2]);

		} else if (strCmd == "CARRIER") {
			if (strOp == "ID")		Get_CarrierIdReport(strArg[0], strArg[1], strArg[2]);
			if (strOp == "OUT")		Get_CarrierOutReport(strArg[0], strArg[1], strArg[2]);
			if (strOp == "IN")		Get_CarrierInReport(strArg[0], strArg[1], strArg[2], strArg[3], strArg[4]);

		} 
		else if (strCmd == "UNIT")
		{
			if (strOp == "REPORT") Get_UnitProcessingTimeReport(strArg[0], strArg[1], strArg[2], strArg[3], strArg[4], strArg[5]);
			if (strOp == "STATE") Get_UnitState(strArg[0]);
			if (strOp == "COUNT") Get_UnitMaterialCount(strArg[0], strArg[1], strArg[2], strArg[3], strArg[4]);
		} 
		else if ( strCmd == "ACCESS")
		{
			if (strOp == "CHANGED") Get_AccessChanged(strArg[0]);
		}
		else if ( strCmd == "DOWN")
		{
			if(strOp == "REPORT") Get_DownAction(strArg[0], strArg[1], strArg[2], strArg[3], strArg[4], strArg[5], strArg[6]);
		}
	}

	return 0;
}

///////////////////////////////////////////////////////////////////////////////
// Get Command

void CHandler::Get_OperUpdate(CString sOperId)
{
	gData.sOperId = sOperId;
}

void CHandler::Get_EquipState(CString sState, CString sOperId)
{
	int nState = atoi(sState);
	gData.sOperId = sOperId;
	g_objHost.Set_S6F11_EquipState(nState, 0);
}


void CHandler::Get_UnitState(CString sState)
{
	int nState = atoi(sState);
	g_objHost.Set_S6F11_UnitState(nState);
}

void CHandler::Get_UnitMaterialCount(CString sMDCount, CString sPortNo, CString sInputCnt, CString sOK, CString sNG )
{
	g_objHost.Set_S6F11_UnitMaterialReport(sMDCount, sPortNo, sInputCnt, sOK, sNG);
	//int nState = atoi(sState);
	//g_objHost.Set_S6F11_UnitState(nState);
}

void CHandler::Get_UnitProcessingTimeReport(CString sLotID, CString sProcessID, CString sModelID, CString sRecipe, CString sTactTime, CString sCycleTime)
{
	g_objHost.Set_S6F11_UnitProcessingTimeReport(sLotID, sProcessID, sModelID, sRecipe, sTactTime, sCycleTime);
}

void CHandler::Get_DownAction(CString sActionCode, CString sActionDetail, CString sStartTime, CString sEndTime, CString sErrNo, CString sErrCat, CString sErrMsg)
{
	g_objHost.Set_S6F11_DownActionReport(sActionCode, sActionDetail, sStartTime, sEndTime, sErrNo, sErrCat, sErrMsg);
}


void CHandler::Get_ErrorUpdate(CString sFlag, CString sErrNo, CString sErrCat)
{
	int nFlag = atoi(sFlag);
	int nErrNo = atoi(sErrNo);
	int nErrCat = atoi(sErrCat);
	CString strErrFile, strErrMsg;

	strErrFile.Format("%s\\%s", gsCurrentDir, gData.sErrFile);
	CIniFileCS INI(strErrFile);
	if (!INI.Check_File()) { AfxMessageBox(strErrFile + " File Not Found!!!"); return; }

	gData.sAlarmTxt = INI.Get_String("ERROR", sErrNo, "");

	if (nFlag == 1) {
		g_objHost.Set_S6F11_EquipState(3, nErrNo, nErrCat);	//Down
		g_objHost.Set_S6F11_UnitState(3);
		g_objHost.Set_S5F1_Alarm(1, nErrNo);
	} else {
		g_objHost.Set_S5F1_Alarm(0, nErrNo);
		g_objHost.Set_S6F11_EquipState(1, 0);		//Run
		g_objHost.Set_S6F11_UnitState(1);
	}
}

void CHandler::Get_ControlState(CString sFlag, CString sOperId)
{
	gData.sOperId = sOperId;
	int nState = atoi(sFlag);
	if (g_objHost.Is_Connected()) g_objHost.Set_S6F11_ControlState(nState);	// 1:Online, 2:Offline
	if (nState == 1)			  g_objHost.Set_S6F11_EquipState(2, 0);	// Idle
}

void CHandler::Get_LotStart(CString sLotId, CString sMGZId, CString sSlot, CString sTrayID, CString sRecipe)
{
	g_objHost.Set_S6F11_LotStart(sLotId, sMGZId, sSlot, sTrayID, sRecipe);
}

void CHandler::Get_LotEnd(CString sLotId, CString sMZId, CString sTrayId, CString sRecipe, CString sHCount, CString sOk, CString sNg)
{
	int nOk = atoi(sOk);
	int nNg = atoi(sNg);
	int nHCount = atoi(sHCount);
	g_objHost.Set_S6F11_LotEnd(sLotId, sMZId, sTrayId, sRecipe, nHCount, nOk, nNg);
	
	//g_objCommon.Set_LabelPrinter(gMes.sLabelPrint);//Label Print Send
}

void CHandler::Get_LotAbort(CString sLotId)
{
	g_objHost.Set_S6F11_LotAbort(sLotId);
}


void CHandler::Get_CmEnd(CString sLotId, CString sCmId, CString sResult, CString sNgCode, CString sFmMZID, CString sFmCarID, CString sFmPocket, CString sToCarID, CString sToPocket, CString sROSResult)
{
	g_objHost.Set_S6F11_CmEnd(sLotId, sCmId, sResult, sNgCode, sFmMZID, sFmCarID, sFmPocket, sToCarID, sToPocket, sROSResult);
}

void CHandler::Get_IdleReport(CString sOperId, CString sSTime, CString sETime, CString sCode, CString sText, CString sType)
{
	gData.sOperId = sOperId;
	// 	gIdle.nCount = nCount;	// CNS 요청으로 첫번째 1개만 전송
	gIdle.sStartTime = sSTime;
	gIdle.sEndTime = sETime;
	gIdle.sCode = sCode;
	gIdle.sText = sText;
	if (sType == "1") g_objHost.Set_S6F11_IdleReportSet(TRUE);	//Idle Start
	else if (sType == "2")  g_objHost.Set_S6F11_IdleReportSet(FALSE);	//Idle End
	else g_objHost.Set_S6F11_IdleReasonReport();
}

void CHandler::Get_AccessChanged(CString sAccessMode)
{
	g_objHost.Set_S6F11_AccessModeChanged(sAccessMode);
}

void CHandler::Get_RecipeList(CString sRecipeData)
{
	char chSep = ',';
	CString sOption, sCount;

	AfxExtractSubString(sOption, sRecipeData, 2, chSep);
	AfxExtractSubString(sCount,  sRecipeData, 3, chSep);

	if (sOption == "1") {	//CurrentRecipe
		AfxExtractSubString(gData.sCurrentRecipe, sRecipeData, 4, chSep);
		g_objHost.Set_S1F4();
	} else {				//All Recipe
		gData.nRcpCount = atoi(sCount);
		for (int i = 0; i < 100; i++) {
			AfxExtractSubString(gData.sRecipList[i], sRecipeData, i + 4, chSep);
			if (i+1 >= gData.nRcpCount) break;
		}
		g_objHost.Set_S7F20();
	}
}

void CHandler::Get_CmRequest(CString sLotId, CString sCmId)
{
	g_objHost.Set_S6F11_CmRequest(sLotId, sCmId);
}

void CHandler::Get_TerminalOK()
{
	g_objHost.Set_S6F11_Terminal();
}

void CHandler::Get_MGZIdReport(CString sType, CString sMGZId)
{
	g_objHost.Set_S6F11_MGZIDReport(sType, sMGZId);
}

void CHandler::Get_MGZIdRemove(CString sType, CString sMGZId, CString sRecipe)
{
	g_objHost.Set_S6F11_MGZIDRemove(sType, sMGZId, sRecipe);
}

void CHandler::Get_CarrierIdReport(CString sType, CString sMGZID, CString sCarrierID)
{
	g_objHost.Set_S6F11_CarrierIDReport(sType, sMGZID, sCarrierID);
}

void CHandler::Get_CarrierOutReport(CString sMGZID, CString sCarrierID, CString sSlotNo)
{
	g_objHost.Set_S6F11_CarrierOutReport(sMGZID, sCarrierID, sSlotNo);
}

void CHandler::Get_CarrierInReport(CString sType, CString sLotId, CString sMGZID, CString sCarrierID, CString sSlotNo)
{
	g_objHost.Set_S6F11_CarrierInReport(sType, sLotId, sMGZID, sCarrierID, sSlotNo);
}

///////////////////////////////////////////////////////////////////////////////
// Set Command

void CHandler::Set_LotStart()
{
	CString strSend;
	strSend.Format("LOT,START,%s,%s,%d,%s,%s", gMes.sHostLotId, gMes.sHostRecipe, gMes.nHostCmCount, gMes.sHostProcID, gMes.sHostModel);
	Send_Command(strSend);
}

void CHandler::Set_CmResult()
{
	char chSep = ',';
	CString strTemp, strSend;
	CString strNgCode = "", strNgText = "";

	if (gMes.sPDHostJudge == "NG") {
		strNgCode = "00"; strNgText = "NON";

		AfxExtractSubString(strTemp, gMes.sPDHostDetail, 1, chSep);	// 혼입검사 우선
		if (strTemp == "NG") {
			strSend.Format("CM,RESULT,%s,%s,%s,02,혼입검사", gMes.sPDHostLotId, gMes.sPDHostCmId, gMes.sPDHostJudge);
			Send_Command(strSend);
		
		} else {
			for(int i = 0; i < 10; i++) {
				AfxExtractSubString(strTemp, gMes.sPDHostDetail, i, chSep);
				if (strTemp != "NG") continue;

				strNgCode.Format("%02d", i + 1);
				if (i == 0) strNgText = "성능검사";
				if (i == 1) strNgText = "혼입검사";
				if (i == 2) strNgText = "VERSION 체크";
				if (i == 3) strNgText = "WEEK CODE 체크";
				if (i == 4) strNgText = "NA";
				if (i == 5) strNgText = "COSMECTIC 판정값";
				if (i == 6) strNgText = "NA";
				if (i == 7) strNgText = "NA";
				if (i == 8) strNgText = "NA";
				if (i == 9) strNgText = "등록된 모듈 체크";
				break;
			}
		}
	}
	strSend.Format("CM,RESULT,%s,%s,%s,%s,%s", gMes.sPDHostLotId, gMes.sPDHostCmId, gMes.sPDHostJudge, strNgCode, strNgText);
	Send_Command(strSend);
}

void CHandler::Set_ModuleFail()
{
	CString strSend;
	strSend.Format("CM,FAIL,%s,%s,%s,%s", gMes.sCancelLotId, gMes.sCancelModule, gMes.sCancelCode, gMes.sCancelText);
	Send_Command(strSend);
}

void CHandler::Set_ControlState(int nFlag)
{
	CString strSend;
	strSend.Format("CONTROL,STATE,%d", nFlag);	// 1:Online, 2:Offline
	Send_Command(strSend);
}

void CHandler::Set_LotCancel()
{
	CString strSend;
	strSend.Format("LOT,CANCEL,%s,%s,%s", gMes.sCancelLotId, gMes.sCancelCode, gMes.sCancelText);
	Send_Command(strSend);
}

void CHandler::Set_RecipeListRequest(BOOL bList)
{
	CString strSend;
	if (bList)	strSend.Format("RECIPE,REQUEST,0");	//All Recipe
	else		strSend.Format("RECIPE,REQUEST,1");	//Current Recipe
	Send_Command(strSend);
}

void CHandler::Set_HostMsg(CString sMsg)
{
	CString strSend; 

	strSend.Format("HOST,MESSAGE,%s", sMsg);
	g_objHandler.Send_Command(strSend);
}

void CHandler::Set_TimeSync()
{
	CString strSend;
	strSend.Format("TIME,UPDATE");
	Send_Command(strSend);
}

void CHandler::Set_MGZConfirm()
{
	CString strSend;
	strSend.Format("MGZ,CONFIRM,%s", gMes.sHostMGZID);
	Send_Command(strSend);
}

void CHandler::Set_MGZCancel()
{
	CString strSend;
	strSend.Format("MGZ,CANCEL,%s,%s,%s", gMes.sCancelMGZID, gMes.sCancelCode, gMes.sCancelText);
	Send_Command(strSend);
}

void CHandler::Set_CarrierConfirm()
{
	CString strSend;
	strSend.Format("CARRIER,CONFIRM,%s", gMes.sHostTrayID);
	Send_Command(strSend);
}

void CHandler::Set_CarrierCancel()
{
	CString strSend;
	strSend.Format("CARRIER,CANCEL,%s,%s,%s", gMes.sCancelTrayID, gMes.sCancelCode, gMes.sCancelText);
	Send_Command(strSend);
}


void CHandler::Set_IdleReasonCode(map<CString, CString>& data)
{
	CString sCode, sText, sData, sTemp;

	map<CString, CString>::iterator iter;

	sData.Empty();

	for (iter = data.begin(); iter != data.end(); ++iter)
	{
		sCode = iter->first;       
		sText = iter->second;  

		sTemp.Format("%s,%s", sCode, sText);
		sData += sTemp;
	}

	CString strSend;
	strSend.Format("CODE,IDLEREASON,%s", sData);
	Send_Command(strSend);
}

void CHandler::Set_DownActionCode(map<CString, CString>& data)
{
	CString sCode, sText, sData, sTemp;

	map<CString, CString>::iterator iter;

	sData.Empty();

	for (iter = data.begin(); iter != data.end(); ++iter)
	{
		sCode = iter->first;       
		sText = iter->second;  

		sTemp.Format("|%s|%s", sCode, sText);
		sData += sTemp;
	}

	CString strSend;
	strSend.Format("CODE,DOWNACTION,%s", sData);
	Send_Command(strSend);
}

void CHandler::Set_DownStartTime(CString sTime)
{
	CString strSend;
	strSend.Format("TIME,DOWNSTART,%s", sTime);
	Send_Command(strSend);
}

///////////////////////////////////////////////////////////////////////////////

void CHandler::Send_Command(CString sSend)
{
	CString strLog, strMsg, strSendSocket;

	strSendSocket.Format("@%s\n", sSend);

	char chSend[2003] = { 0 };	// Max 1000
	int nLength = strSendSocket.GetLength();
	memcpy(chSend, (LPSTR)(LPCSTR)strSendSocket, nLength);

	if (!m_Server.Write_Socket(m_nClientIdx, (BYTE*)chSend, nLength)) return;

	// Handler Log ////////////////////////////////////////////////////////////
	strLog.Format("[->] %s", sSend);
	g_objLogFile.Save_HandlerLog(strLog);

	strMsg.Format("[->] %s", sSend);
	CMesAgentDlg *pMainDlg = (CMesAgentDlg*)AfxGetMainWnd();
	pMainDlg->Set_HandlerMsg(strMsg);
}

///////////////////////////////////////////////////////////////////////////////




