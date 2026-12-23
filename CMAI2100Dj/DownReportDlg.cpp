// DownReportDlg.cpp : 구현 파일입니다.
//

#include "stdafx.h"
#include "CMAI2100.h"
#include "DownReportDlg.h"
#include "afxdialogex.h"

#include "MesAgent.h"
#include "LogFile.h"

CDownReportDlg g_dlgDownReport;

IMPLEMENT_DYNAMIC(CDownReportDlg, CDialogEx)

CDownReportDlg::CDownReportDlg(CWnd* pParent /*=NULL*/)
	: CDialogEx(CDownReportDlg::IDD, pParent)
{

}

CDownReportDlg::~CDownReportDlg()
{
}

void CDownReportDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_LBL_TITLE, m_LabelTitle);
	for (int i = 0; i < 5; i++) DDX_Control(pDX, IDC_LABEL_0 + i, m_Label[i]);
	DDX_Control(pDX, IDC_STC_ALM_CAT, m_stcAlmCatNo);
	DDX_Control(pDX, IDC_CBO_DOWNREASONCAT, m_cboDownReasonCat);
	DDX_Control(pDX, IDC_CBO_DOWNREASON, m_cboDownReason);
	DDX_Control(pDX, IDC_CBO_DOWNACTION, m_cboDownAction);
	DDX_Control(pDX, IDC_CBO_DOWNACTIONDETAIL, m_cboDownActionDetail);
	
	DDX_Control(pDX, IDC_STC_ALARMTIME, m_stcAlmTime);

	DDX_Control(pDX, IDC_EDT_ACTION_DETAIL, m_edtActionDetail);
}


BEGIN_MESSAGE_MAP(CDownReportDlg, CDialogEx)
	ON_WM_SHOWWINDOW()
	ON_WM_TIMER()
	ON_CBN_SELCHANGE(IDC_CBO_DOWNACTIONDETAIL, &CDownReportDlg::OnCbnSelchangeCboDownactiondetail)
	ON_BN_CLICKED(IDC_BTN_REPORT, &CDownReportDlg::OnBnClickedBtnReport)
	ON_EN_CHANGE(IDC_EDT_ACTION_DETAIL, &CDownReportDlg::OnEnChangeEdtActionDetail)
END_MESSAGE_MAP()


// CDownReportDlg 메시지 처리기입니다.


BOOL CDownReportDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	Initial_Controls();
		
	CString strErrPick, strMiddle, strMiddleMsg;

	if (gData.nLanguage == 0) strErrPick = gsCurrentDir + "\\System\\ErrorList_KOR.ini";
	else					  strErrPick = gsCurrentDir + "\\System\\ErrorList_ENG.ini";
	CIniFileCS INI(strErrPick);
	if (!INI.Check_File()) {
		AfxMessageBox("ErrorList.ini File Not Found!!!");
		return FALSE;
	}
	m_cboDownReason.ResetContent();
	for(int i = 0; i < 5; i++)
	{
		strMiddle.Format("%02d", i+1);
		strMiddleMsg = INI.Get_String("CAT_TYPE_01", strMiddle, "");
		m_cboDownReason.AddString(strMiddleMsg);
	}

	for(int i = 0; i < 7; i++)
	{
		strMiddle.Format("%02d", i+1);
		strMiddleMsg = INI.Get_String("CAT_TYPE_02", strMiddle, "");
		m_cboDownReason.AddString(strMiddleMsg);
	}

	for(int i = 0; i < 6; i++)
	{
		strMiddle.Format("%02d", i+1);
		strMiddleMsg = INI.Get_String("CAT_TYPE_03", strMiddle, "");
		m_cboDownReason.AddString(strMiddleMsg);
	}

	for(int i = 0; i < 9; i++)
	{
		strMiddle.Format("%02d", i+1);
		strMiddleMsg = INI.Get_String("CAT_TYPE_04", strMiddle, "");
		m_cboDownReason.AddString(strMiddleMsg);
	}

	for(int i = 0; i < 5; i++)
	{
		strMiddle.Format("%02d", i+1);
		strMiddleMsg = INI.Get_String("CAT_TYPE_05", strMiddle, "");
		m_cboDownReason.AddString(strMiddleMsg);
	}

	for(int i = 0; i < 4; i++)
	{
		strMiddle.Format("%02d", i+1);
		strMiddleMsg = INI.Get_String("CAT_TYPE_06", strMiddle, "");
		m_cboDownReason.SetWindowText(strMiddleMsg);
	}

	for(int i = 0; i < 7; i++)
	{
		strMiddle.Format("%02d", i+1);
		strMiddleMsg = INI.Get_String("CAT_TYPE_07", strMiddle, "");
		m_cboDownReason.AddString(strMiddleMsg);
	}

	for(int i = 0; i < 5; i++)
	{
		strMiddle.Format("%02d", i+1);
		strMiddleMsg = INI.Get_String("CAT_TYPE_08", strMiddle, "");
		m_cboDownReason.SetWindowText(strMiddleMsg);
	}

	for(int i = 0; i < 1; i++)
	{
		strMiddle.Format("%02d", i+1);
		strMiddleMsg = INI.Get_String("CAT_TYPE_99", strMiddle, "");
		m_cboDownReason.AddString(strMiddleMsg);
	}

	CString sAction, sDetail, sKey;

	m_cboDownAction.ResetContent();
	m_cboDownActionDetail.ResetContent();
	for(int i = 1; ;i++)
	{
		sKey.Format("%02d", i);
		sAction = INI.Get_String("DOWN_ACTION", sKey, "");
		sDetail = INI.Get_String("ACTION_DETAIL", sKey, "");

		m_cboDownAction.AddString(sAction);
		m_cboDownActionDetail.AddString(sDetail);

		if(sAction == "") break;
	}	
	
	return TRUE;  // return TRUE unless you set the focus to a control
	// 예외: OCX 속성 페이지는 FALSE를 반환해야 합니다.
}


BOOL CDownReportDlg::PreTranslateMessage(MSG* pMsg)
{
	if (pMsg->message == WM_SYSKEYDOWN)
	{
		if (pMsg->wParam == VK_F4)
		{
			// Alt + F4 차단
			return TRUE;
		}
	}

	if (pMsg->message == WM_KEYDOWN && (pMsg->wParam == VK_RETURN || pMsg->wParam == VK_ESCAPE))
		return TRUE;

	return CDialogEx::PreTranslateMessage(pMsg);
}


void CDownReportDlg::OnShowWindow(BOOL bShow, UINT nStatus)
{
	CDialogEx::OnShowWindow(bShow, nStatus);

	if (bShow) 
	{
		g_objLogFile.Save_HandlerLog("[Down Report] Down Report Show");

		SYSTEMTIME time;
		GetLocalTime(&time);
				
		

		CString sTempCat;
		sTempCat.Format("00004%s", gAlm.sAlmCatMajor);

		if(gDown.bPDT) m_stcAlmCatNo.SetWindowText("0000000");
		else m_stcAlmCatNo.SetWindowText(sTempCat);
		m_edtActionDetail.SetWindowText("");

		CString strErrPick, strMiddle, strMiddleMsg;

		if (gData.nLanguage == 0) strErrPick = gsCurrentDir + "\\System\\ErrorList_KOR.ini";
		else					  strErrPick = gsCurrentDir + "\\System\\ErrorList_ENG.ini";
		CIniFileCS INI(strErrPick);
		if (!INI.Check_File()) {
			AfxMessageBox("ErrorList.ini File Not Found!!!");
			return;
		}

		
		////////////////////// Down Action 
		// Keep the category captured at alarm onset, including a pending manual selection.
		m_cboDownReasonCat.SetCurSel(-1);
		m_cboDownReason.SetCurSel(-1);
		if (CMesAgent::IsValidAlmCat(gAlm.sAlmCatMajor))
		{
			for (int k = 0; k < m_cboDownReasonCat.GetCount(); ++k)
			{
				if (m_cboDownReasonCat.GetItemData(k) == (DWORD_PTR)atoi(gAlm.sAlmCatMajor))
				{
					m_cboDownReasonCat.SetCurSel(k);
					break;
				}
			}
			CString section = "CAT_TYPE_" + gAlm.sAlmCatMajor;
			CString reason = INI.Get_String(section, gAlm.sAlmCatMiddle, "");
			m_cboDownReason.SetCurSel(m_cboDownReason.FindStringExact(-1, reason));
		}
		else if (!gDown.bPDT)
			m_stcAlmCatNo.SetWindowText("Select category");

		CString strTime;
		
		if(gDown.bPDT) 
		{
			g_objMesAgent.Set_EquipState(eEquipState::DOWN);	
			g_objMesAgent.Set_UnitState(eEquipState::DOWN);	
			strTime.Format("%04d-%02d-%02d %02d:%02d:%02d", time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute, time.wSecond);            
		}
		else
		{
			strTime.Format("%04d-%02d-%02d %s", time.wYear, time.wMonth, time.wDay, gData.sAlarmTime[0]);            
		}				
		m_stcAlmTime.SetWindowText(strTime);		
	} 
	else
	{
		KillTimer(0);
	}

	
}


void CDownReportDlg::OnTimer(UINT_PTR nIDEvent)
{
	// TODO: 여기에 메시지 처리기 코드를 추가 및/또는 기본값을 호출합니다.

	CDialogEx::OnTimer(nIDEvent);
}


void CDownReportDlg::OnBnClickedBtnReport()
{
	CString strReasonCat, strReason, strActionCode, strActionDetail;

	int nIndex = m_cboDownReasonCat.GetCurSel();

	if (nIndex != CB_ERR)
	{
		m_cboDownReasonCat.GetLBText(nIndex, strReasonCat);
	}

	const int category = nIndex == CB_ERR ? 0 : (int)m_cboDownReasonCat.GetItemData(nIndex);
	if (!gDown.bPDT && (category < 1 || category > 99))
	{
		AfxMessageBox("Select a valid Down Reason Category.");
		return;
	}

	if (!strReasonCat.IsEmpty())
	{
		// Pass
	}
	else
	{
		AfxMessageBox("Please Input Down Reason Cat");
		return;
	}


	nIndex = m_cboDownReason.GetCurSel();
	if (nIndex != CB_ERR)
	{
		m_cboDownReason.GetLBText(nIndex, strReason);
	}
	if (!strReason.IsEmpty())
	{
		// Pass
	}
	else
	{
		AfxMessageBox("Please Input Down Reason");
		return;
	}

	nIndex = m_cboDownAction.GetCurSel();
	if (nIndex != CB_ERR)
	{
		m_cboDownAction.GetLBText(nIndex, strActionCode);
	}
	if (!strActionCode.IsEmpty())
	{
		// Pass
	}
	else
	{
		AfxMessageBox("Please Input Down Action");
		return;
	}

	strActionDetail.Empty();
	m_edtActionDetail.GetWindowText(strActionDetail);

	//Comma check 
	if (strActionDetail.Find(',') >= 0) {
		AfxMessageBox(_T("Commas are not allowed in Action Detail."));
		m_edtActionDetail.SetFocus();
		return;
	}

	if(gDown.bPDT)
	{
		//pass
	}
	else if(strActionDetail.GetLength() < 5)
	{
		AfxMessageBox("Please Input Action Detail more than 5 string");
		return;
	}

	SYSTEMTIME time;
	GetLocalTime(&time);

	gDown.sDownEndTime.Format("%04d%02d%02d%02d%02d%02d", time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute, time.wSecond);		
	
	if(gDown.bPDT)
	{		
		if (!g_objMesAgent.Set_DownActionReport(strActionCode, strActionDetail, gDown.sDownStartTime, gDown.sDownEndTime, 0, 0, "PDT"))
		{
			AfxMessageBox("PDT report failed. Check MES connection and retry.");
			return;
		}
		g_objMesAgent.Set_EquipState(eEquipState::IDLE);	
		g_objMesAgent.Set_UnitState(eEquipState::IDLE);
		gDown.bPDT = FALSE;
	}		
	else
	{
		CString selected;
		selected.Format("%02d", category);
		if (!CMesAgent::IsValidAlmCat(gAlm.sAlmCatMajor))
		{
			if (!g_objMesAgent.Set_ErrorUpdate(1, gDown.strErrNo, selected))
			{
				AfxMessageBox("Alarm update failed. Check MES connection and retry.");
				return;
			}
			gAlm.sAlmCatMajor = selected;
		}
		if (!g_objMesAgent.Set_ErrorUpdate(0, gDown.strErrNo, selected) ||
			!g_objMesAgent.Set_DownActionReport(strActionCode, strActionDetail, gDown.sDownStartTime,
				gDown.sDownEndTime, gDown.nErrorNo, category, gDown.strErrMsg))
		{
			AfxMessageBox("Down report failed. Check MES connection and retry.");
			return;
		}
		gAlm.sAlmCatMajor = selected;
	}	
	gDown.bDownHappen = FALSE;
	gDown.bDownClear = TRUE;

	g_objLogFile.Save_HandlerLog("[Down Report] Report button Cliecked");
	ShowWindow(SW_HIDE);
}


void CDownReportDlg::Initial_Controls() 
{
	m_LabelTitle.Init_Ctrl("바탕", 24, TRUE, RGB(0xFF, 0xFF, 0xFF),RGB(0x2F, 0x20, 0xA0));

	for (int i = 0; i < 5; i++) m_Label[i].Init_Ctrl("바탕", 16, TRUE, RGB(0xFF, 0xFF, 0xFF), RGB(0x60, 0x60, 0x60));

	m_stcAlmTime.Init_Ctrl("바탕", 16, TRUE, RGB(0x00, 0x00, 0x00), RGB(0xE0, 0xF0, 0xF0));	

	m_cboDownReasonCat.Init_Ctrl("바탕", 16, TRUE, RGB(0x00, 0x00, 0x00), RGB(0xE0, 0xF0, 0xF0));

	m_cboDownReason.Init_Ctrl("바탕", 16, TRUE, RGB(0x00, 0x00, 0x00), RGB(0xE0, 0xF0, 0xF0));
	m_cboDownAction.Init_Ctrl("바탕", 16, TRUE, RGB(0x00, 0x00, 0x00), RGB(0xE0, 0xF0, 0xF0));
	m_cboDownActionDetail.Init_Ctrl("바탕", 16, TRUE, RGB(0x00, 0x00, 0x00), RGB(0xE0, 0xF0, 0xF0));

	m_stcAlmTime.Init_Ctrl("바탕", 16, TRUE, RGB(0x00, 0x00, 0x00), RGB(0xE0, 0xF0, 0xF0));
	m_stcAlmCatNo.Init_Ctrl("바탕", 16, TRUE, RGB(0x00, 0x00, 0x00), RGB(0xE0, 0xF0, 0xF0));

	m_edtActionDetail.Init_Ctrl("바탕", 16, TRUE, RGB(0x00, 0x00, 0x00), RGB(0xE0, 0xF0, 0xF0));
}

void CDownReportDlg::Set_DownActionCboList(CString sData)
{
	
	CString sCode, sText;

	int i = 1, j = 2;
	BOOL bCode = FALSE, bText = FALSE;
	m_cboDownReasonCat.ResetContent();
	while(TRUE)
	{
		bCode = AfxExtractSubString(sCode, sData, i, '|');
		bText = AfxExtractSubString(sText, sData, j, '|');

		if (!bCode || !bText) break;

		CString major = sCode.Right(2);
		int index = m_cboDownReasonCat.AddString(sText);
		if (index >= 0 && CMesAgent::IsValidAlmCat(major))
			m_cboDownReasonCat.SetItemData(index, atoi(major));
		i += 2; j += 2;		
	}		
}


void CDownReportDlg::OnCbnSelchangeCboDownactiondetail()
{
	CString sText;
	m_cboDownActionDetail.GetWindowText(sText);
	m_edtActionDetail.SetWindowText(sText);
}

void CDownReportDlg::OnEnChangeEdtActionDetail()
{
	CString text;
    m_edtActionDetail.GetWindowText(text);

    if (text.Replace(',', ' ') == 0)
        return;

	int selectionStart, selectionEnd;
	m_edtActionDetail.GetSel(selectionStart, selectionEnd);
	m_edtActionDetail.SetWindowText(text);
	m_edtActionDetail.SetSel(selectionStart, selectionEnd);
}
