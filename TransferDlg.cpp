/*
 * Copyright (C) 2011-2026 MicroSIP (http://www.microsip.org)
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#include "stdafx.h"
#include "TransferDlg.h"
#include "MainDlg.h"
#include "langpack.h"
#include "settings.h"

TransferDlg::TransferDlg(CWnd* pParent /*=NULL*/)
    : CThemeDialog(TransferDlg::IDD, pParent)
{
    Create(IDD, pParent);
}

TransferDlg::~TransferDlg(void)
{
}

int TransferDlg::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (langPack.rtl) {
        ModifyStyleEx(0, WS_EX_LAYOUTRTL);
    }
    return 0;
}

BOOL TransferDlg::OnInitDialog()
{
    m_bAllowDark = true;
    CThemeDialog::OnInitDialog();
    TranslateDialog(this->m_hWnd);

    CFont* font = this->GetFont();
    LOGFONT lf;
    font->GetLogFont(&lf);
    lf.lfHeight = MulDiv(16, dpiY, 96);
    m_font.CreateFontIndirect(&lf);

    m_combobox.SetFont(&m_font);

    GetDlgItem(IDC_KEY_1)->SetFont(&m_font);
    GetDlgItem(IDC_KEY_2)->SetFont(&m_font);
    GetDlgItem(IDC_KEY_3)->SetFont(&m_font);
    GetDlgItem(IDC_KEY_4)->SetFont(&m_font);
    GetDlgItem(IDC_KEY_5)->SetFont(&m_font);
    GetDlgItem(IDC_KEY_6)->SetFont(&m_font);
    GetDlgItem(IDC_KEY_7)->SetFont(&m_font);
    GetDlgItem(IDC_KEY_8)->SetFont(&m_font);
    GetDlgItem(IDC_KEY_9)->SetFont(&m_font);
    GetDlgItem(IDC_KEY_0)->SetFont(&m_font);
    GetDlgItem(IDC_KEY_STAR)->SetFont(&m_font);
    GetDlgItem(IDC_KEY_GRATE)->SetFont(&m_font);

    return TRUE;
}

void TransferDlg::SetDropDownWidth(CComboBox& combo)
{
    if (!::IsWindow(combo.GetSafeHwnd())) {
        return;
    }
    CDC* pDC = combo.GetDC();
    if (!pDC) {
        return;
    }
    CFont* pOldFont = pDC->SelectObject(combo.GetFont());

    int maxWidth = 0;

    int count = combo.GetCount();
    for (int i = 0; i < count; ++i)
    {
        CString text;
        combo.GetLBText(i, text);

        CSize size = pDC->GetTextExtent(text);
        maxWidth = max(maxWidth, size.cx);
    }

    pDC->SelectObject(pOldFont);
    combo.ReleaseDC(pDC);

    maxWidth += GetSystemMetrics(SM_CXVSCROLL) + 10;

    combo.SetDroppedWidth(maxWidth);
}

void TransferDlg::LoadFromContacts(Contact* selectedContact)
{
    ClearDropdown();
    int selectedIndex = -1;
    bool hasStarred = false;
    POSITION pos = mainDlg->pageContacts->contacts.GetHeadPosition();
    while (pos) {
        Contact* contact = mainDlg->pageContacts->contacts.GetNext(pos);
        if (contact->starred) {
            hasStarred = true;
            break;
        }
    };
    pos = mainDlg->pageContacts->contacts.GetHeadPosition();
    int i = 0;
    while (pos) {
        Contact* contact = mainDlg->pageContacts->contacts.GetNext(pos);
        if (!hasStarred || contact->starred) {
            if (selectedContact == contact) {
                selectedIndex = i;
            }
            std::vector<CString> itemsNumber;
            std::vector<CString> itemsType;
            itemsNumber.push_back(contact->number);
            itemsType.push_back(_T(""));
            if (!contact->phone.IsEmpty()) {
                itemsNumber.push_back(contact->phone);
                itemsType.push_back(Translate(_T("Phone:")));
            }
            if (!contact->mobile.IsEmpty()) {
                itemsNumber.push_back(contact->mobile);
                itemsType.push_back(Translate(_T("Mobile:")));
            }
            for (size_t j = 0; j < itemsNumber.size(); ++j)
            {
                CString& number = itemsNumber[j];
                CString& type = itemsType[j];
                CString str;
                if (type.IsEmpty()) {
                    str.Format(_T("%s \x2013 %s"), contact->name, number);
                }
                else {
                    str.Format(_T("%s \x2013 %s %s"), contact->name, type, number);
                }
                int n = m_combobox.AddString(str);
                CString* pNumber = new CString(number);
                m_combobox.SetItemData(n, (DWORD_PTR)pNumber);
            }
            i++;
        }
    }
    if (selectedIndex != -1) {
        m_combobox.SetCurSel(selectedIndex);
    }
    SetDropDownWidth(m_combobox);
}

void TransferDlg::ClearDropdown()
{
    int n = m_combobox.GetCount();
    for (int i = 0; i < n; i++) {
        CString* number = (CString*)m_combobox.GetItemData(i);
        delete number;
    }
    m_combobox.ResetContent();
}

void TransferDlg::OnDestroy()
{
    if (mainDlg->transferDlg == this) {
        mainDlg->transferDlg = nullptr;
    }
    ClearDropdown();
    CThemeDialog::OnDestroy();
}

void TransferDlg::PostNcDestroy()
{
    if (mainDlg->transferDlg == this) {
        mainDlg->transferDlg = nullptr;
    }
    CThemeDialog::PostNcDestroy();
    delete this;
}

void TransferDlg::DoDataExchange(CDataExchange* pDX)
{
    CThemeDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_NUMBER, m_combobox);
}

BEGIN_MESSAGE_MAP(TransferDlg, CThemeDialog)
    ON_WM_CREATE()
    ON_WM_SYSCOMMAND()
    ON_WM_CLOSE()
    ON_WM_DESTROY()
    ON_BN_CLICKED(IDOK, &TransferDlg::OnBnClickedOk)
    ON_BN_CLICKED(IDCANCEL, &TransferDlg::OnBnClickedCancel)
    ON_BN_CLICKED(IDC_TRANSFER_ATTENDED, &TransferDlg::OnBnClickedAttnded)
    ON_BN_CLICKED(IDC_TRANSFER_BLIND, &TransferDlg::OnBnClickedBlind)
    ON_BN_CLICKED(IDC_KEY_1, &TransferDlg::OnBnClickedKey1)
    ON_BN_CLICKED(IDC_KEY_2, &TransferDlg::OnBnClickedKey2)
    ON_BN_CLICKED(IDC_KEY_3, &TransferDlg::OnBnClickedKey3)
    ON_BN_CLICKED(IDC_KEY_4, &TransferDlg::OnBnClickedKey4)
    ON_BN_CLICKED(IDC_KEY_5, &TransferDlg::OnBnClickedKey5)
    ON_BN_CLICKED(IDC_KEY_6, &TransferDlg::OnBnClickedKey6)
    ON_BN_CLICKED(IDC_KEY_7, &TransferDlg::OnBnClickedKey7)
    ON_BN_CLICKED(IDC_KEY_8, &TransferDlg::OnBnClickedKey8)
    ON_BN_CLICKED(IDC_KEY_9, &TransferDlg::OnBnClickedKey9)
    ON_BN_CLICKED(IDC_KEY_STAR, &TransferDlg::OnBnClickedKeyStar)
    ON_BN_CLICKED(IDC_KEY_0, &TransferDlg::OnBnClickedKey0)
    ON_BN_CLICKED(IDC_KEY_GRATE, &TransferDlg::OnBnClickedKeyGrate)

END_MESSAGE_MAP()


void TransferDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
    __super::OnSysCommand(nID, lParam);
}

void TransferDlg::OnClose()
{
    DestroyWindow();
}

void TransferDlg::OnBnClickedOk()
{
    if (!GetDlgItem(IDOK)->IsWindowVisible()) {
        return;
    }
    if (Action(action)) {
        OnClose();
    }
}

void TransferDlg::OnBnClickedCancel()
{
    OnClose();
}

void TransferDlg::OnBnClickedAttnded()
{
    if (Action(MSIP_ACTION_ATTENDED_TRANSFER)) {
        OnClose();
    }
}

void TransferDlg::OnBnClickedBlind()
{
    if (Action(MSIP_ACTION_TRANSFER)) {
        OnClose();
    }
}

void TransferDlg::SetAction(msip_action action, pjsua_call_id call_id)
{
    this->action = action;
    callId = call_id;
    bool buttons = false;
    if (action == MSIP_ACTION_TRANSFER || action == MSIP_ACTION_ATTENDED_TRANSFER || action == MSIP_ACTION_FORWARD) {
        if (action == MSIP_ACTION_TRANSFER || action == MSIP_ACTION_ATTENDED_TRANSFER) {
            if (accountSettings.enableFeatureCodeAT
                && !accountSettings.featureCodeAT.IsEmpty()
                ) {
                buttons = true;
            }
        }
        if (buttons || action == MSIP_ACTION_FORWARD) {
            SetWindowText(Translate(_T("Call Transfer")));
        }
        else {
            if (action == MSIP_ACTION_ATTENDED_TRANSFER) {
                SetWindowText(Translate(_T("Attended Transfer")));
            }
            else {
                SetWindowText(Translate(_T("Blind Transfer")));
            }
        }
    }
    if (action == MSIP_ACTION_INVITE) {
        SetWindowText(Translate(_T("Invite to Conference")));
    }
    GetDlgItem(IDOK)->ShowWindow(!buttons ? SW_SHOW : SW_HIDE);
    GetDlgItem(IDC_TRANSFER_ATTENDED)->ShowWindow(buttons ? SW_SHOW : SW_HIDE);
    GetDlgItem(IDC_TRANSFER_BLIND)->ShowWindow(buttons ? SW_SHOW : SW_HIDE);
}

bool TransferDlg::Action(msip_action action)
{
    CString number;
    int i = m_combobox.GetCurSel();
    if (i == -1) {
        m_combobox.GetWindowText(number);
        number.Trim();
    }
    else {
        number = *(CString*)m_combobox.GetItemData(i);
    }
    if (!number.IsEmpty()) {
        mainDlg->messagesDlg->CallAction(action, number, callId);
        return true;
    }
    return false;
}

void TransferDlg::Input(CString digits)
{
    CEdit* edit = (CEdit*)FindWindowEx(m_combobox.m_hWnd, NULL, _T("EDIT"), NULL);
    if (edit) {
        int nLength = edit->GetWindowTextLength();
        edit->SetSel(nLength, nLength);
        edit->ReplaceSel(digits);
    }
}

void TransferDlg::OnBnClickedKey1()
{
    Input(_T("1"));
}

void TransferDlg::OnBnClickedKey2()
{
    Input(_T("2"));
}

void TransferDlg::OnBnClickedKey3()
{
    Input(_T("3"));
}

void TransferDlg::OnBnClickedKey4()
{
    Input(_T("4"));
}

void TransferDlg::OnBnClickedKey5()
{
    Input(_T("5"));
}

void TransferDlg::OnBnClickedKey6()
{
    Input(_T("6"));
}

void TransferDlg::OnBnClickedKey7()
{
    Input(_T("7"));
}

void TransferDlg::OnBnClickedKey8()
{
    Input(_T("8"));
}

void TransferDlg::OnBnClickedKey9()
{
    Input(_T("9"));
}

void TransferDlg::OnBnClickedKeyStar()
{
    Input(_T("*"));
}

void TransferDlg::OnBnClickedKey0()
{
    Input(_T("0"));
}

void TransferDlg::OnBnClickedKeyGrate()
{
    Input(_T("#"));
}
