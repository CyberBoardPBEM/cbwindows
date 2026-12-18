// LibMfc.cpp - Miscellaneous MFC Support Functions
//
// Copyright (c) 1994-2026 By Dale L. Larson & William Su, All Rights Reserved.
//
// Permission is hereby granted, free of charge, to any person obtaining
// a copy of this software and associated documentation files (the
// "Software"), to deal in the Software without restriction, including
// without limitation the rights to use, copy, modify, merge, publish,
// distribute, sublicense, and/or sell copies of the Software, and to
// permit persons to whom the Software is furnished to do so, subject to
// the following conditions:
//
// The above copyright notice and this permission notice shall be
// included in all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
// EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
// MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
// NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE
// LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION
// OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
// WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
//

#include    "stdafx.h"
#include    <WTYPES.H>

#include    <map>

#include    "LibMfc.h"

#if defined(GPLAY)
    #include "../GP/GamDoc.h"
    #include "../GP/Resource.h"
#else
    #include "../GM/GmDoc.h"
    #include "../GM/Resource.h"
    #include "../GM/PalColor.h"
#endif
#include    "WinState.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

/////////////////////////////////////////////////////////////////////////////

static BOOL CALLBACK EnumWindowsProc(HWND hwnd, LPARAM lParam)
{
    uintptr_t* pdwPidOrHandle = reinterpret_cast<uintptr_t*>(lParam);
    DWORD dwPid;
    GetWindowThreadProcessId(hwnd, &dwPid);

    if (dwPid == *pdwPidOrHandle)
    {
        *pdwPidOrHandle = reinterpret_cast<uintptr_t>(hwnd);
        return FALSE;
    }
    return TRUE;
}

HWND FindWindowForProcessID(DWORD dwProcessID)
{
    uintptr_t dwProcIDorHandle = dwProcessID;
    if (EnumWindows(EnumWindowsProc, reinterpret_cast<LPARAM>(&dwProcIDorHandle)) != 0)
        return NULL;                // Didn't find one
    return reinterpret_cast<HWND>(dwProcIDorHandle);
}

// Returns TRUE if succeeded
BOOL FindWindowForProcessIDAndBringToFront(DWORD dwProcessID)
{
    HWND hWnd = FindWindowForProcessID(dwProcessID);
    if (hWnd == NULL)
        return FALSE;
    BringWindowToTop(hWnd);
    return TRUE;
}

/////////////////////////////////////////////////////////////////////////////

BOOL AppendStringToEditBox(wxTextCtrl& edit, const CB::string& strAppend,
    BOOL bEnsureNewline /* = FALSE */)
{
    if (bEnsureNewline)
    {
        CB::string str = edit.GetValue();
        if (!str.empty() && str[str.a_size() - size_t(1)] != '\n')
            AppendStringToEditBox(edit, L"\n", FALSE);
    }
    edit.AppendText(strAppend);
    return TRUE;
}

/////////////////////////////////////////////////////////////////////////////

CDisableMainWindow::CDisableMainWindow(BOOL bDisable /* = TRUE */)
{
    DisableMainWindow(bDisable);
}

CDisableMainWindow::~CDisableMainWindow()
{
    DisableMainWindow(FALSE);
}

void CDisableMainWindow::DisableMainWindow(BOOL bDisable /* = TRUE */)
{
    ASSERT(AfxGetApp() != NULL);
    ASSERT(AfxGetApp()->m_pMainWnd != NULL);

    AfxGetApp()->m_pMainWnd->EnableWindow(!bDisable);
}

CB::string CB::string::LoadString(UINT nID)
{
    CString temp;
    if (!temp.LoadString(nID))
    {
        ASSERT(!"unknown id");
        AfxThrowResourceException();
    }
    return temp;
}

CB::string CB::string::LoadString(int nID)
{
    return LoadString(value_preserving_cast<UINT>(nID));
}

CB::string CB::string::GetModuleFileName(HMODULE hModule)
{
    std::vector<CB::string::value_type> temp;
    for ( ; ; )
    {
        temp.resize(temp.size() + size_t(MAX_PATH));
        CB::string::value_type* ptr = temp.data();
        DWORD rc = ::GetModuleFileName(hModule, ptr, value_preserving_cast<DWORD>(temp.size()));
        if (!rc)
        {
            AfxThrowResourceException();
        }
        else if (rc < value_preserving_cast<DWORD>(temp.size()))
        {
            return ptr;
        }
    }
}

CB::string& CB::string::operator=(const string& other)
{
    wxstr.reset();
    stdwide.reset();
    cp1252 = other.cp1252;
    return *this;
}

CB::string::~string()
{
    static size_t strs;
    static size_t wxstrs;
    static size_t stdwides;
    static class Report
    {
    public:
        ~Report()
        {
            /* WARNING:  don't use CPP20_TRACE here (it creates
                more CB::string instances) */
            TRACE("strs %zu, wxstrs %zu, stdwides %zu\n", strs, wxstrs, stdwides);
        }
    } report;
    ++strs;
    if (wxstr)
    {
        ++wxstrs;
    }
    if (stdwide)
    {
        ++stdwides;
    }
}

CB::string::string(const wxString& s)
{
    wxString temp = wxTextBuffer::Translate(s, wxTextBuffer::typeDefault);
    *this = temp.ToStdWstring();
}

CB::string::string(std::wstring_view s)
{
    wxCharBuffer buf = wxConvLibc.cWC2MB(s.data(), s.size(), nullptr);
    if (!s.empty() && buf.length() == 0)
    {
        AfxThrowInvalidArgException();
    }
    cp1252 = std::string(buf, buf.length());
}

const wxString& CB::string::wx_str() const
{
    if (!wxstr)
    {
        wxstr.reset(new wxString(cp1252.data(), cp1252.size()));
        *wxstr = wxTextBuffer::Translate(*wxstr, wxTextFileType_Unix);
    }
    return *wxstr;
}

const std::wstring& CB::string::std_wstr() const
{
    if (!stdwide)
    {
        wxString temp = wx_str();
        temp = wxTextBuffer::Translate(temp, wxTextBuffer::typeDefault);
        stdwide.reset(new std::wstring(temp.ToStdWstring()));
    }
    return *stdwide;
}

CB::string AfxFormatString1(UINT nIDS, const CB::string& lpsz1)
{
    CString temp;
    AfxFormatString1(temp, nIDS, lpsz1);
    return temp;
}

// CB currently only uses cp1252 strings
/* CB::string will be replacing CString,
    so use (ANSI) CString file format */
namespace {
    void WriteStringLength(CB::Archive& ar, size_t size)
    {
        if (size < size_t(0xff))
        {
            ar << value_preserving_cast<uint8_t>(size);
            return;
        }
        ar << uint8_t(0xff);
        if (size < size_t(0xffff))
        {
            ar << value_preserving_cast<uint16_t>(size);
            return;
        }
        ASSERT(!"untested code");
        ar << uint8_t(0xff);
        ar << uint16_t(0xffff);
        if (size < size_t(0xffffffff))
        {
            ar << value_preserving_cast<uint32_t>(size);
            return;
        }
        ASSERT(!"untested code");
        ar << uint8_t(0xff);
        ar << uint16_t(0xffff);
        ar << uint32_t(0xffffffff);
        ar << uint64_t(size);
    }

    size_t ReadStringLength(CB::Archive& ar)
    {
        {
            uint8_t len8;
            ar >> len8;
            if (len8 < 0xff)
            {
                return len8;
            }
        }
        {
            uint16_t len16;
            ar >> len16;
            if (len16 < 0xffff)
            {
                return len16;
            }
        }
        ASSERT(!"untested code");
        {
            uint32_t len32;
            ar >> len32;
            if (len32 < 0xffffffff)
            {
                return len32;
            }
        }
        ASSERT(!"untested code");
        {
            uint64_t len64;
            ar >> len64;
            if (len64 > SIZE_T_MAX)
            {
                AfxThrowArchiveException(CArchiveException::genericException);
            }
            return value_preserving_cast<size_t>(len64);
        }
    }
}

void CB::string::Serialize(CB::Archive& ar) const
{
#if 0
    CString cs = cp1252.c_str();
    ar << cs;
#else
    WriteStringLength(ar, cp1252.size());
    ar.Write(cp1252.c_str(), value_preserving_cast<UINT>(cp1252.size()));
#endif
}

void CB::string::Serialize(CB::Archive& ar)
{
    wxstr.reset();
    stdwide.reset();
#if 0
    CString cs;
    ar >> cs;
    cp1252 = cs;
#else
    size_t size = ReadStringLength(ar);
    if (size > cp1252.max_size())
    {
        AfxThrowArchiveException(CArchiveException::genericException);
    }
    cp1252.resize(size);
    size_t rc = ar.Read(&cp1252[0], size);
    if (rc != size)
    {
        AfxThrowArchiveException(CArchiveException::genericException);
    }
#endif
}

// emulate CWnd::SendMessageToDescendants()
void CB::SendEventToDescendants(wxWindow& wnd, wxEvent& event, bool deep /*= true*/)
{
    wxWindowList& children = wnd.GetChildren();
    for (wxWindowList::iterator i = children.begin() ; i != children.end() ; ++i)
    {
        (*i)->GetEventHandler()->ProcessEventLocally(event);
        if (deep)
        {
            SendEventToDescendants(**i, event, true);
        }
    }
}

/////////////////////////////////////////////////////////////////////////////
// CB::Document diagnostics

#ifdef _DEBUG
void CB::Document::AssertValid() const
{
    AfxThrowNotSupportedException();
}

void CB::Document::Dump(CDumpContext& dc) const
{
    AfxThrowNotSupportedException();
}

#endif //_DEBUG

// Called by OnSaveDocument and OnOpenDocument to implement standard
// Save/Load behaviour. Re-implement in derived class for custom
// behaviour.
bool CB::Document::DoSaveDocument(const wxString& lpszPathName)
{
    ENSURE(lpszPathName);

    CB::TempFFileOutputStream pFile(lpszPathName);

    if (!pFile.IsOk())
    {
        // wx reports error (asynchronously) automatically
        return false;
    }

    CB::Archive saveArchive(dynamic_cast<CGamDoc&>(*this), pFile, CB::Archive::bNoFlushOnDelete);
    saveArchive.m_bForceFlat = FALSE;
    try
    {
        try
        {
            CWaitCursor wait;
            Serialize(saveArchive);     // save me
            saveArchive.Close();
        }
        catch (CException* e)
        {
            CB::string err = std::format(L"{}", *e);
            e->Delete();
            throw std::runtime_error(err.std_str());
        }
    }
    catch (std::exception& e)
    {
        CB::string err = std::format(L"Save {} exception:  {}", lpszPathName, e.what());
        wxMessageBox(err,
                        CB::GetAppName(),
                        wxOK | wxICON_EXCLAMATION);
        return FALSE;
    }

    SetModifiedFlag(FALSE);     // back to unmodified

    return TRUE;        // success
}

// based on MFC source, but adapted for CB
bool CB::Document::DoOpenDocument(const wxString& lpszPathName)
{
#ifdef _DEBUG
    if (IsModified())
        TRACE(traceAppMsg, 0, "Warning: OnOpenDocument replaces an unsaved document.\n");
#endif

    ENSURE(lpszPathName);

    wxFFileInputStream pFile(lpszPathName);
    if (!pFile.IsOk())
    {
        // wx reports error (asynchronously) automatically
        return false;
    }

    DeleteContents();
    SetModifiedFlag();  // dirty during de-serialize

    CB::Archive loadArchive(dynamic_cast<CGamDoc&>(*this), pFile, CB::Archive::bNoFlushOnDelete);
    loadArchive.m_bForceFlat = FALSE;
    try
    {
        try
        {
            CWaitCursor wait;
            if (pFile.GetLength() != 0)
                Serialize(loadArchive);     // load me
            loadArchive.Close();
        }
        catch (CException* e)
        {
            CB::string err = std::format(L"{}", *e);
            e->Delete();
            throw std::runtime_error(err.std_str());
        }
    }
    catch (std::exception& e)
    {
        DeleteContents();   // remove failed contents
        // avoid close doc msg box
        SetModifiedFlag(false);

        CB::string err = std::format(L"Open {} error:  {}", lpszPathName, e.what());
        wxMessageBox(err,
                        CB::GetAppName(),
                        wxOK | wxICON_EXCLAMATION);
        return FALSE;
    }

    SetModifiedFlag(FALSE);     // start off with unmodified

    return TRUE;
}

CB::View::View() = default;
CB::View::~View() = default;

CGamDoc& CB::View::GetDocument()
{
    wxDocument& doc = CheckedDeref(wxView::GetDocument());
    wxASSERT(dynamic_cast<CGamDoc*>(&doc));
    return static_cast<CGamDoc&>(doc);
}

const CB::DocChildFrame& CB::View::DoGetFrame() const
{
    const wxWindow& frame = CheckedDeref(wxView::GetFrame());
    wxASSERT(dynamic_cast<const CB::DocChildFrame*>(&frame));
    return static_cast<const CB::DocChildFrame&>(frame);
}

void CB::View::OnActivateView(bool activate,
                        wxView *activeView,
                        wxView *deactiveView)
{
    /* if this frame was already active,
        don't freeze because thaw forces redraw */
    if (activate &&
        (deactiveView ? deactiveView->GetFrame() : nullptr) != &GetFrame())
    {
        wxWindow& mainWnd = GetMainWndWx();
        CB::FreezeUntilIdleMixin* freezer = dynamic_cast<CB::FreezeUntilIdleMixin*>(&mainWnd);
        if (freezer)
        {
            freezer->FreezeUntilIdle();
        }
    }
    wxView::OnActivateView(activate, activeView, deactiveView);
}

void CB::View::OnDraw(wxDC * dc)
{
    CPP20_TRACE("{}({})\n", __func__, *this);
    wxASSERT(!"not impl");
}

// for CB, forward events to window here
bool CB::View::TryBefore(wxEvent& event)
{
    /* wx expects TryBefore() to be checked before the event
        handlers specific to the current class, and I think
        the wxWindow handlers are equivalent to what wx would
        expect to be the wxView handlers, so check them after
        base class TryBefore() */
    if (wxView::TryBefore(event))
    {
        return true;
    }

    /* KLUDGE:  there is time during doc setup where
                wxGbxProjView exists, but can't create
                corresponding window because the doc
                isn't ready yet */
    wxWindowList& children = GetFrame().GetChildren();
    if (children.empty())
    {
        return false;
    }

    /* only process wxFocusEvent for setting focus to
        view's frame or descendants */
    if (event.GetEventType() == wxEVT_KILL_FOCUS)
    {
        return false;
    }
    else
    {
        wxFocusEvent* fe = dynamic_cast<wxFocusEvent*>(&event);
        if (fe)
        {
            wxASSERT(fe->GetEventType() == wxEVT_SET_FOCUS &&
                fe->GetEventObject() &&
                dynamic_cast<wxWindow*>(fe->GetEventObject()));
            if (!GetFrame().IsDescendant(static_cast<wxWindow*>(fe->GetEventObject())))
            {
                return false;
            }
        }
    }

    // only process wxChildFocusEvent for frame's (strict) descendants
    wxChildFocusEvent* cfe = dynamic_cast<wxChildFocusEvent*>(&event);
    if (cfe)
    {
        if (&GetFrame() == cfe->GetWindow() ||
            !GetWindow().IsDescendant(cfe->GetWindow()))
        {
            return false;
        }
    }

    if (dynamic_cast<wxWindowCreateEvent*>(&event))
    {
        /* KLUDGE:  passing this to window causes
            problems because vwbitedit isn't ready,
            and I don't know of a need for this,
            so drop it */
        return false;
    }

    // view shouldn't process a different window's mouse events
    if (dynamic_cast<wxMouseEvent*>(&event) &&
        event.GetEventObject() != &GetWindow())
    {
        return false;
    }

    // view shouldn't process a different window's paint events
    if (dynamic_cast<wxPaintEvent*>(&event) &&
        event.GetEventObject() != &GetWindow())
    {
//CPP20_TRACE("{}({})->{}({}):  reject\n", typeid(*this).name(), (void*)this, __func__, event);
        return false;
    }

    // view shouldn't process a different window's WinState events
    if (dynamic_cast<WinStateEvent*>(&event) &&
        event.GetEventObject() != &GetWindow())
    {
//CPP20_TRACE("{}({})->{}({}({})):  reject\n", typeid(*this).name(), (void*)this, __func__, typeid(event).name(), (void*)&event);
        return false;
    }

    // view shouldn't process a different window's context menu events
    if (dynamic_cast<wxContextMenuEvent*>(&event) &&
        event.GetEventObject() != &GetWindow())
    {
CPP20_TRACE("{}({})->{}({}):  reject\n", typeid(*this).name(), (void*)this, __func__, event);
        return false;
    }

    // view shouldn't process a different window's navigation events
    if (dynamic_cast<wxNavigationKeyEvent*>(&event) &&
        event.GetEventObject() != &GetWindow())
    {
//CPP20_TRACE("{}({})->{}({}({})):  reject\n", typeid(*this).name(), (void*)this, __func__, typeid(event).name(), (void*)&event);
        return false;
    }

    return GetWindow().ProcessWindowEventLocally(event);
}

CB::FreezeUntilIdleMixin::FreezeUntilIdleMixin(wxWindow& inw) :
    w(inw)
{
    w.Bind(wxEVT_IDLE, &FreezeUntilIdleMixin::OnIdle, this);
}

CB::FreezeUntilIdleMixin::~FreezeUntilIdleMixin()
{
    w.Unbind(wxEVT_IDLE, &FreezeUntilIdleMixin::OnIdle, this);
}

void CB::FreezeUntilIdleMixin::FreezeUntilIdle()
{
    if (!scheduleThaw)
    {
        w.Freeze();
        scheduleThaw = true;
    }
}

void CB::FreezeUntilIdleMixin::OnIdle(wxIdleEvent& event)
{
    if (scheduleThaw)
    {
        w.Thaw();
        scheduleThaw = false;
    }
    event.Skip();
}

CB::ToolTip::~ToolTip()
{
    Enable(false);

    // can't use ++it because Delete invalidates it
    for (auto it = toolInfos.begin() ;
        it != toolInfos.end() ;
        it = toolInfos.begin())
    {
        if (it->rect)
        {
            Delete(it->wnd, *it->rect);
        }
        else
        {
            Delete(it->wnd);
        }
    }
}

void CB::ToolTip::Enable(bool b)
{
    enabled = b;
    if (enabled)
    {
        if (!toolInfos.empty())
        {
            wxWindow& wnd = toolInfos.front().wnd.get();
            if (delayMs < 0)
            {
                delayMs = wxSystemSettingsNative::GetMetric(wxSYS_DCLICK_MSEC, &wnd);
            }
            if (reshowMs < 0)
            {
                reshowMs = wxSystemSettingsNative::GetMetric(wxSYS_DCLICK_MSEC, &wnd) / 5;
            }
            if (autopopMs < 0)
            {
                autopopMs = wxSystemSettingsNative::GetMetric(wxSYS_DCLICK_MSEC, &wnd) * 10;
            }
            /* TODO:  do we need to synthesize a mouse move in
                        case mouse is already in a tool? */
        }
    }
    else
    {
        CloseTipWindow();
        state = sNoTool;
        Stop();
    }
}

// set maximum width for the new tooltips: -1 disables wrapping
void CB::ToolTip::SetMaxWidth(int width)
{
    maxWidth = width;
}

void CB::ToolTip::TrackActivate(wxWindow& wnd, bool b)
{
    wxASSERT(!b || (!IsRunning() && state == sNoTool));
    auto it = std::find_if(toolInfos.begin(), toolInfos.end(),
                            [&wnd](const ToolInfo& ti)
                            {
                                return &ti.wnd.get() == &wnd &&
                                    !ti.rect;
                            });
    if (it == toolInfos.end() && !b)
    {
        return;
    }
    wxASSERT(it != toolInfos.end());

    it->flags = Flags(it->flags & (~TRACK_ON) | (b ? TRACK_ON : 0));

    // show/hide the tooltip immediately
    if (b && !tipWindow)
    {
        wxASSERT(tipTool == toolInfos.end());
        tipTool = it;
        state = sDisplayWait;
        Notify();
    }
    else if (!b && tipWindow)
    {
        CloseTipWindow();
    }
}

void CB::ToolTip::TrackPosition(wxPoint screenPt)
{
    wxASSERT(tipTool != toolInfos.end() &&
            (tipTool->flags & Flags(TRACK_ON)));

    if (tipWindow)
    {
        tipWindow->SetPosition(screenPt);
    }
}

void CB::ToolTip::Add(wxWindow& wnd, std::optional<wxRect>&& rect,
                            wxString&& tip, Flags flags)
{
    // center shouldn't move, track should move
    wxASSERT((flags & (CENTER | TRACK)) != (CENTER | TRACK));
    wxASSERT(!rect || !rect->IsEmpty());

    auto it = std::find_if(toolInfos.begin(), toolInfos.end(),
                            [&wnd](const ToolInfo& ti)
                            {
                                return &ti.wnd.get() == &wnd;
                            });
    wxASSERT(it == toolInfos.end() ||
                rect && it->rect ||
                "full window only permitted when using one tool");

    // if first tool on this wnd, bind move handler
    if (it == toolInfos.end())
    {
        wnd.Bind(wxEVT_MOTION, &ToolTip::OnMouseMove, this);
        /* leaving the window may need to be handled
            as a move to a location outside the tool */
        wnd.Bind(wxEVT_LEAVE_WINDOW, &ToolTip::OnMouseMove, this);
    }
    toolInfos.emplace_back(wnd, std::move(rect), std::move(tip), flags);
    Enable(enabled);
}

void CB::ToolTip::Delete(wxWindow& wnd, std::optional<wxRect> rect)
{
    auto it = std::find_if(toolInfos.begin(), toolInfos.end(),
                            [&wnd, &rect](const ToolInfo& ti)
                            {
                                return &ti.wnd.get() == &wnd &&
                                        ti.rect == rect;
                            });
    if (it == toolInfos.end())
    {
        return;
    }

    if (it == tipTool)
    {
        CloseTipWindow();
        Stop();
        state = sNoTool;
    }
    toolInfos.erase(it);

    // if no more tools on this wnd, unbind move handler
    it = std::find_if(toolInfos.begin(), toolInfos.end(),
                        [&wnd](const ToolInfo& ti)
                        {
                            return &ti.wnd.get() == &wnd;
                        });
    if (it == toolInfos.end())
    {
        wnd.Unbind(wxEVT_MOTION, &ToolTip::OnMouseMove, this);
        wnd.Unbind(wxEVT_LEAVE_WINDOW, &ToolTip::OnMouseMove, this);
    }
}

// wxTimer
void CB::ToolTip::Notify()
{
    switch (state)
    {
        case sDisplayWait:
        {
            wxASSERT(tipTool != toolInfos.end());
            wxRect screenRect;
            if (tipTool->rect)
            {
                screenRect = wxRect(tipTool->wnd.get().ClientToScreen(tipTool->rect->GetTopLeft()),
                    tipTool->rect->GetSize());
            }
            else
            {
                screenRect = tipTool->wnd.get().GetScreenRect();
            }
            tipWindow = wxTipWindow::New(&tipTool->wnd.get(),
                tipTool->tip, maxWidth != -1 ? maxWidth : std::numeric_limits<wxCoord>::max(),
                &screenRect);
            if (tipTool->flags & CENTER)
            {
                wxCoord center = screenRect.GetLeft() + screenRect.GetWidth() / 2;
                wxCoord left = center - tipWindow->GetRect().GetWidth() / 2;
                tipWindow->Move(left, screenRect.GetBottom() + 1);
            }
            StartOnce(autopopMs);
            state = sDisplay;
            break;
        }
        case sDisplay:
        {
            // autopop
            // don't re-show tooltip until it's the new tip
            auto temp = tipTool;
            CloseTipWindow();
            tipTool = temp;
            Stop();
            break;
        }
        default:
            wxASSERT(!"why is timer running?");
    }
}

void CB::ToolTip::OnMouseMove(wxMouseEvent& event)
{
    event.Skip();
    if (!enabled)
    {
        return;
    }

    wxASSERT(wxDynamicCast(event.GetEventObject(), wxWindow));
    wxWindow& wnd = *static_cast<wxWindow*>(event.GetEventObject());
    const wxPoint& pt = event.GetPosition();

    auto it = std::find_if(toolInfos.begin(), toolInfos.end(),
                            [&wnd, &pt](const ToolInfo& ti) {
                                return &ti.wnd.get() == &wnd &&
                                        (!ti.rect || ti.rect->Contains(pt));
                            });
    if (it != toolInfos.end() &&
        !it->rect &&
        event.GetEventType() == wxEVT_LEAVE_WINDOW)
    {
        it = toolInfos.end();
    }

    if (it != toolInfos.end())
    {
        switch (state)
        {
            case sNoTool:
                wxASSERT(tipTool == toolInfos.end());
                if (StartOnce(delayMs))
                {
                    state = sDisplayWait;
                }
                else
                {
                    wxASSERT(!"start timer error");
                }
                break;
            case sDisplayWait:
                if (it != tipTool)
                {
                    // restart delay
                    if (!StartOnce(delayMs))
                    {
                        wxASSERT(!"start timer error");
                    }
                }
                // else do nothing
                break;
            case sDisplay:
                if (it != tipTool)
                {
                    CloseTipWindow();
                    if (StartOnce(reshowMs))
                    {
                        state = sDisplayWait;
                    }
                    else
                    {
                        wxASSERT(!"start timer error");
                        state = sDisplay;
                    }
                }
                // else do nothing
                break;
        }
    }
    else
    {
        CloseTipWindow();
        state = sNoTool;
        Stop();
    }
    tipTool = it;
}

void CB::ToolTip::CloseTipWindow()
{
    if (tipWindow)
    {
        tipWindow->Close();
        wxASSERT(!tipWindow);
    }
    tipTool = toolInfos.end();
}

CB::ToolTip::ToolInfo::ToolInfo(wxWindow& w, std::optional<wxRect>&& r, wxString&& t, Flags f) :
    wnd(w),
    rect(std::move(r)),
    tip(std::move(t)),
    flags(f)
{
}

void CB::InflateAndNormalize(wxRect& rect, int dx, int dy)
{
    if (dx < 0 && abs(2*dx) > rect.GetWidth())
    {
        wxASSERT(!"needs testing");
        /* the sides will move so far that
            left and right will swap
        newleft = oldright + dx
                === oldleft + width + dx
                === oldleft + -1*-width + -1*-dx
                === oldleft + -1*(-width + -dx)
                === oldleft - (-width + -dx)
                === oldleft - (-width + abs(dx))
                === oldleft - (abs(dx) - width)
        newright = oldleft - dx
                === oldright - width - dx
                === oldright + (- width - dx)
                === oldright + (-width + -dx)
                === oldright + (-width + abs(dx))
                === oldright + (abs(dx) - width)
        */
        dx = abs(dx) - rect.GetWidth();
    }
    if (dy < 0 && abs(2*dy) > rect.GetHeight())
    {
        wxASSERT(!"needs testing");
        dy = abs(dy) - rect.GetHeight();
    }
    rect.Inflate(dx, dy);
}

CB::string CB::GetFileExt(const wxFileDialog& dlg)
{
    return std::filesystem::path(CB::string(dlg.GetPath())).extension().string().substr(1);
}

namespace CB
{
    int ToWxID(int id)
    {
        switch (id)
        {
            case ID_EDIT_CLEAR:
                return wxID_CLEAR;
            case ID_EDIT_COPY:
                return wxID_COPY;
            case ID_EDIT_PASTE:
                return wxID_PASTE;
            case ID_EDIT_UNDO:
                return wxID_UNDO;
            default:
#if defined(GPLAY)
                switch (id)
                {
                    case ID_ACT_AUTOSTACK_DECK:
                        return XRCID("ID_ACT_AUTOSTACK_DECK");
                    case ID_ACT_COMPOUNDMOVE_BEGIN:
                        return XRCID("ID_ACT_COMPOUNDMOVE_BEGIN");
                    case ID_ACT_COMPOUNDMOVE_DISCARD:
                        return XRCID("ID_ACT_COMPOUNDMOVE_DISCARD");
                    case ID_ACT_COMPOUNDMOVE_END:
                        return XRCID("ID_ACT_COMPOUNDMOVE_END");
                    case ID_ACT_DOMESSAGE:
                        return XRCID("ID_ACT_DOMESSAGE");
                    case ID_ACT_LOCK_SUSPEND:
                        return XRCID("ID_ACT_LOCK_SUSPEND");
                    case ID_ACT_LOCKOBJECT:
                        return XRCID("ID_ACT_LOCKOBJECT");
                    case ID_ACT_PLOTDISCARD:
                        return XRCID("ID_ACT_PLOTDISCARD");
                    case ID_ACT_PLOTDONE:
                        return XRCID("ID_ACT_PLOTDONE");
                    case ID_ACT_RELEASE_OWNERSHIP:
                        return XRCID("ID_ACT_RELEASE_OWNERSHIP");
                    case ID_ACT_ROTATE_0:
                        return XRCID("ID_ACT_ROTATE_0");
                    case ID_ACT_ROTATE_30:
                        return XRCID("ID_ACT_ROTATE_30");
                    case ID_ACT_ROTATE_45:
                        return XRCID("ID_ACT_ROTATE_45");
                    case ID_ACT_ROTATE_60:
                        return XRCID("ID_ACT_ROTATE_60");
                    case ID_ACT_ROTATE_90:
                        return XRCID("ID_ACT_ROTATE_90");
                    case ID_ACT_ROTATE_120:
                        return XRCID("ID_ACT_ROTATE_120");
                    case ID_ACT_ROTATE_135:
                        return XRCID("ID_ACT_ROTATE_135");
                    case ID_ACT_ROTATE_150:
                        return XRCID("ID_ACT_ROTATE_150");
                    case ID_ACT_ROTATE_180:
                        return XRCID("ID_ACT_ROTATE_180");
                    case ID_ACT_ROTATE_210:
                        return XRCID("ID_ACT_ROTATE_210");
                    case ID_ACT_ROTATE_225:
                        return XRCID("ID_ACT_ROTATE_225");
                    case ID_ACT_ROTATE_240:
                        return XRCID("ID_ACT_ROTATE_240");
                    case ID_ACT_ROTATE_270:
                        return XRCID("ID_ACT_ROTATE_270");
                    case ID_ACT_ROTATE_300:
                        return XRCID("ID_ACT_ROTATE_300");
                    case ID_ACT_ROTATE_315:
                        return XRCID("ID_ACT_ROTATE_315");
                    case ID_ACT_ROTATE_330:
                        return XRCID("ID_ACT_ROTATE_330");
                    case ID_ACT_ROTATEGROUP:
                        return XRCID("ID_ACT_ROTATEGROUP");
                    case ID_ACT_ROTATEREL:
                        return XRCID("ID_ACT_ROTATEREL");
                    case ID_ACT_SET_OWNER:
                        return XRCID("ID_ACT_SET_OWNER");
                    case ID_ACT_SHUFFLE_SELECTED:
                        return XRCID("ID_ACT_SHUFFLE_SELECTED");
                    case ID_ACT_SIMULATE_SPECTATOR:
                        return XRCID("ID_ACT_SIMULATE_SPECTATOR");
                    case ID_ACT_STACK:
                        return XRCID("ID_ACT_STACK");
                    case ID_ACT_TAKE_OWNERSHIP:
                        return XRCID("ID_ACT_TAKE_OWNERSHIP");
                    case ID_ACT_TOBACK:
                        return XRCID("ID_ACT_TOBACK");
                    case ID_ACT_TOFRONT:
                        return XRCID("ID_ACT_TOFRONT");
                    case ID_ACT_TURNOVER:
                        return XRCID("ID_ACT_TURNOVER");
                    case ID_ACT_TURNOVER_PREV:
                        return XRCID("ID_ACT_TURNOVER_PREV");
                    case ID_ACT_TURNOVER_RANDOM:
                        return XRCID("ID_ACT_TURNOVER_RANDOM");
                    case ID_ACT_TURNOVER_SELECT:
                        return XRCID("ID_ACT_TURNOVER_SELECT");
                    case ID_ACTIONS_ROLLDICE:
                        return XRCID("ID_ACTIONS_ROLLDICE");
                    case ID_DEBUG_MOVELIST:
                        return XRCID("ID_DEBUG_MOVELIST");
                    case ID_DEBUG_PIECETABLE:
                        return XRCID("ID_DEBUG_PIECETABLE");
                    case ID_EDIT_BRD2FILE:
                        return XRCID("ID_EDIT_BRD2FILE");
                    case ID_EDIT_BRDPROP:
                        return XRCID("ID_EDIT_BRDPROP");
                    case ID_EDIT_CREATE_GEOMORPHIC:
                        return XRCID("ID_EDIT_CREATE_GEOMORPHIC");
                    case ID_EDIT_CREATE_PLAYERS:
                        return XRCID("ID_EDIT_CREATE_PLAYERS");
                    case ID_EDIT_CREATETRAY:
                        return XRCID("ID_EDIT_CREATETRAY");
                    case ID_EDIT_EDIT_PLAYERS:
                        return XRCID("ID_EDIT_EDIT_PLAYERS");
                    case ID_EDIT_ELEMENT_TEXT:
                        return XRCID("ID_EDIT_ELEMENT_TEXT");
                    case ID_EDIT_IMPORTPCEGROUPS:
                        return XRCID("ID_EDIT_IMPORTPCEGROUPS");
                    case ID_EDIT_SCNPROPERTIES:
                        return XRCID("ID_EDIT_SCNPROPERTIES");
                    case ID_EDIT_SELALLMARKERS:
                        return XRCID("ID_EDIT_SELALLMARKERS");
                    case ID_EDIT_SELECTBOARDS:
                        return XRCID("ID_EDIT_SELECTBOARDS");
                    case ID_EDIT_SELECTGAMEPIECES:
                        return XRCID("ID_EDIT_SELECTGAMEPIECES");
                    case ID_FILE_CHANGE_GAME_OWNER:
                        return XRCID("ID_FILE_CHANGE_GAME_OWNER");
                    case ID_FILE_CREATE_REFEREE:
                        return XRCID("ID_FILE_CREATE_REFEREE");
                    case ID_FILE_DISCARDRECORDING:
                        return XRCID("ID_FILE_DISCARDRECORDING");
                    case ID_FILE_LOADMOVES:
                        return XRCID("ID_FILE_LOADMOVES");
                    case ID_FILE_SAVE_GAME_AS_SCENARIO:
                        return XRCID("ID_FILE_SAVE_GAME_AS_SCENARIO");
                    case ID_FILE_SENDMOVES2FILE:
                        return XRCID("ID_FILE_SENDMOVES2FILE");
                    case ID_INDICATOR_CELLNUM:
                        return XRCID("ID_INDICATOR_CELLNUM");
                    case ID_INDICATOR_COMPMOVE:
                        return XRCID("ID_INDICATOR_COMPMOVE");
                    case ID_PBCK_AUTO_STEP:
                        return XRCID("ID_PBCK_AUTO_STEP");
                    case ID_PBCK_CLOSEHIST:
                        return XRCID("ID_PBCK_CLOSEHIST");
                    case ID_PBCK_DISCARD:
                        return XRCID("ID_PBCK_DISCARD");
                    case ID_PBCK_END:
                        return XRCID("ID_PBCK_END");
                    case ID_PBCK_FINISH:
                        return XRCID("ID_PBCK_FINISH");
                    case ID_PBCK_NEXT:
                        return XRCID("ID_PBCK_NEXT");
                    case ID_PBCK_NEXTHIST:
                        return XRCID("ID_PBCK_NEXTHIST");
                    case ID_PBCK_PREVIOUS:
                        return XRCID("ID_PBCK_PREVIOUS");
                    case ID_PBCK_READMESSAGE:
                        return XRCID("ID_PBCK_READMESSAGE");
                    case ID_PBCK_SKIP_KEEP_IND:
                        return XRCID("ID_PBCK_SKIP_KEEP_IND");
                    case ID_PBCK_START:
                        return XRCID("ID_PBCK_START");
                    case ID_PBCK_STEP_CMOVES:
                        return XRCID("ID_PBCK_STEP_CMOVES");
                    case ID_PBCK_STEP_TO_NEXT_HIST:
                        return XRCID("ID_PBCK_STEP_TO_NEXT_HIST");
                    case ID_PPROJITEM_DELETE:
                        return XRCID("ID_PPROJITEM_DELETE");
                    case ID_PPROJITEM_EDIT:
                        return XRCID("ID_PPROJITEM_EDIT");
                    case ID_PPROJITEM_PROPERTIES:
                        return XRCID("ID_PPROJITEM_PROPERTIES");
                    case ID_PPROJITEM_VIEW:
                        return XRCID("ID_PPROJITEM_VIEW");
                    case ID_PTOOL_LINE:
                        return XRCID("ID_PTOOL_LINE");
                    case ID_PTOOL_PLOTMOVE:
                        return XRCID("ID_PTOOL_PLOTMOVE");
                    case ID_PTOOL_SELECT:
                        return XRCID("ID_PTOOL_SELECT");
                    case ID_PTOOL_TEXTBOX:
                        return XRCID("ID_PTOOL_TEXTBOX");
                    case ID_VIEW_BOARD_ROTATE180:
                        return XRCID("ID_VIEW_BOARD_ROTATE180");
                    case ID_VIEW_DRAW_IND_ON_TOP:
                        return XRCID("ID_VIEW_DRAW_IND_ON_TOP");
                    case ID_VIEW_FULLSCALEBRD:
                        return XRCID("ID_VIEW_FULLSCALEBRD");
                    case ID_VIEW_HALFSCALEBRD:
                        return XRCID("ID_VIEW_HALFSCALEBRD");
                    case ID_VIEW_MARKERPAL:
                        return XRCID("ID_VIEW_MARKERPAL");
                    case ID_VIEW_PIECES:
                        return XRCID("ID_VIEW_PIECES");
                    case ID_VIEW_SAVE_WIN_STATE:
                        return XRCID("ID_VIEW_SAVE_WIN_STATE");
                    case ID_VIEW_SHOW_TIP_OWNER:
                        return XRCID("ID_VIEW_SHOW_TIP_OWNER");
                    case ID_VIEW_SHOW_TIP_TEXT:
                        return XRCID("ID_VIEW_SHOW_TIP_TEXT");
                    case ID_VIEW_SMALLSCALEBRD:
                        return XRCID("ID_VIEW_SMALLSCALEBRD");
                    case ID_VIEW_SNAPGRID:
                        return XRCID("ID_VIEW_SNAPGRID");
                    case ID_VIEW_TOGGLESCALE:
                        return XRCID("ID_VIEW_TOGGLESCALE");
                    case ID_VIEW_TRAYA:
                        return XRCID("ID_VIEW_TRAYA");
                    case ID_VIEW_TRAYB:
                        return XRCID("ID_VIEW_TRAYB");
                    default:
                        return wxID_NONE;
                }
#else
                wxASSERT(!"dead code");
                switch (id)
                {
                    case ID_BUGFIX_DUMPBADTILES:
                        return XRCID("ID_BUGFIX_DUMPBADTILES");
                    case ID_COLOR_FOREGROUND:
                        return XRCID("ID_COLOR_FOREGROUND");
                    case ID_COLOR_BACKGROUND:
                        return XRCID("ID_COLOR_BACKGROUND");
                    case ID_COLOR_TRANSPARENT:
                        return XRCID("ID_COLOR_TRANSPARENT");
                    case ID_COLOR_CUSTOM:
                        return XRCID("ID_COLOR_CUSTOM");
                    case ID_DUMP_TILEDATA:
                        return XRCID("ID_DUMP_TILEDATA");
                    case ID_DWG_DRAWABOVEGRID:
                        return XRCID("ID_DWG_DRAWABOVEGRID");
                    case ID_DWG_FONT:
                        return XRCID("ID_DWG_FONT");
                    case ID_DWG_TOBACK:
                        return XRCID("ID_DWG_TOBACK");
                    case ID_DWG_TOFRONT:
                        return XRCID("ID_DWG_TOFRONT");
                    case ID_EDIT_CREATEBOARD:
                        return XRCID("ID_EDIT_CREATEBOARD");
                    case ID_EDIT_CREATEMARKGROUP:
                        return XRCID("ID_EDIT_CREATEMARKGROUP");
                    case ID_EDIT_CREATEPIECEGROUP:
                        return XRCID("ID_EDIT_CREATEPIECEGROUP");
                    case ID_EDIT_CREATETILEGROUP:
                        return XRCID("ID_EDIT_CREATETILEGROUP");
                    case ID_EDIT_GBOXPROPERTIES:
                        return XRCID("ID_EDIT_GBOXPROPERTIES");
                    case ID_EDIT_LAYER_BASE:
                        return XRCID("ID_EDIT_LAYER_BASE");
                    case ID_EDIT_LAYER_TILE:
                        return XRCID("ID_EDIT_LAYER_TILE");
                    case ID_EDIT_LAYER_TOP:
                        return XRCID("ID_EDIT_LAYER_TOP");
                    case ID_EDIT_MOVE:
                        return XRCID("ID_EDIT_MOVE");
                    case ID_EDIT_PASTEBITMAPFROMFILE:
                        return XRCID("ID_EDIT_PASTEBITMAPFROMFILE");
                    case ID_EXPORT_GAMEBOX:
                        return XRCID("ID_EXPORT_GAMEBOX");
                    case ID_IMAGE_BOARDMASK:
                        return XRCID("ID_IMAGE_BOARDMASK");
                    case ID_IMAGE_GRIDLINES:
                        return XRCID("ID_IMAGE_GRIDLINES");
                    case ID_INDICATOR_CELLNUM:
                        return XRCID("ID_INDICATOR_CELLNUM");
                    case ID_ITOOL_PENCIL:
                        return XRCID("ID_ITOOL_PENCIL");
                    case ID_ITOOL_SELECT:
                        return XRCID("ID_ITOOL_SELECT");
                    case ID_ITOOL_BRUSH:
                        return XRCID("ID_ITOOL_BRUSH");
                    case ID_ITOOL_FILL:
                        return XRCID("ID_ITOOL_FILL");
                    case ID_ITOOL_TEXT:
                        return XRCID("ID_ITOOL_TEXT");
                    case ID_ITOOL_LINE:
                        return XRCID("ID_ITOOL_LINE");
                    case ID_ITOOL_RECT:
                        return XRCID("ID_ITOOL_RECT");
                    case ID_ITOOL_OVAL:
                        return XRCID("ID_ITOOL_OVAL");
                    case ID_ITOOL_FILLRECT:
                        return XRCID("ID_ITOOL_FILLRECT");
                    case ID_ITOOL_FILLOVAL:
                        return XRCID("ID_ITOOL_FILLOVAL");
                    case ID_ITOOL_DROPPER:
                        return XRCID("ID_ITOOL_DROPPER");
                    case ID_ITOOL_COLORCHANGE:
                        return XRCID("ID_ITOOL_COLORCHANGE");
                    case ID_LINE_WIDTH:
                        return XRCID("ID_LINE_WIDTH");
                    case ID_PROJECT_CHGID:
                        return XRCID("ID_PROJECT_CHGID");
                    case ID_PROJECT_LOADTILEFILE:
                        return XRCID("ID_PROJECT_LOADTILEFILE");
                    case ID_PROJECT_SAVETILEFILE:
                        return XRCID("ID_PROJECT_SAVETILEFILE");
                    case ID_STICKY_DRAWTOOLS:
                        return XRCID("ID_STICKY_DRAWTOOLS");
                    case ID_TOOL_ARROW:
                        return XRCID("ID_TOOL_ARROW");
                    case ID_TOOL_DROPPER:
                        return XRCID("ID_TOOL_DROPPER");
                    case ID_TOOL_ERASER:
                        return XRCID("ID_TOOL_ERASER");
                    case ID_TOOL_FILL:
                        return XRCID("ID_TOOL_FILL");
                    case ID_TOOL_LINE:
                        return XRCID("ID_TOOL_LINE");
                    case ID_TOOL_OVAL:
                        return XRCID("ID_TOOL_OVAL");
                    case ID_TOOL_POLYGON:
                        return XRCID("ID_TOOL_POLYGON");
                    case ID_TOOL_RECT:
                        return XRCID("ID_TOOL_RECT");
                    case ID_TOOL_SETVISIBLESCALE:
                        return XRCID("ID_TOOL_SETVISIBLESCALE");
                    case ID_TOOL_SUSPENDSCALEVISIBILITY:
                        return XRCID("ID_TOOL_SUSPENDSCALEVISIBILITY");
                    case ID_TOOL_TEXT:
                        return XRCID("ID_TOOL_TEXT");
                    case ID_TOOL_TILE:
                        return XRCID("ID_TOOL_TILE");
                    case ID_TOOLS_BRDPROPS:
                        return XRCID("ID_TOOLS_BRDPROPS");
                    case ID_TOOLS_BRDSNAPGRID:
                        return XRCID("ID_TOOLS_BRDSNAPGRID");
                    case ID_VIEW_FULLSCALE:
                        return XRCID("ID_VIEW_FULLSCALE");
                    case ID_VIEW_GRIDLINES:
                        return XRCID("ID_VIEW_GRIDLINES");
                    case ID_VIEW_HALFSCALE:
                        return XRCID("ID_VIEW_HALFSCALE");
                    case ID_VIEW_SMALLSCALE:
                        return XRCID("ID_VIEW_SMALLSCALE");
                    case ID_VIEW_TOGGLE_SCALE:
                        return XRCID("ID_VIEW_TOGGLE_SCALE");
                    case ID_VIEW_ZOOMIN:
                        return wxID_ZOOM_IN;
                    case ID_VIEW_ZOOMOUT:
                        return wxID_ZOOM_OUT;
                    default:
                        return wxID_NONE;
                }
#endif
        }
    }
}

BOOL CB::RelayOnCmdMsg(wxEvtHandler& dest,
                        UINT nID, int nCode, void* pExtra,
                        AFX_CMDHANDLERINFO* pHandlerInfo,
                        bool moreHandlers/* = false */)
{
    switch (nCode)
    {
        case CN_COMMAND:
        {
            // MFC uses this as part of its CN_UPDATE_COMMAND_UI
            if (pHandlerInfo)
            {
                /* MFC checks whether handler exists, but that's
                not possible in wx
                (see https://groups.google.com/g/wx-dev/c/DD9CYFAjbdM/m/ndNP3TZXBgAJ),
                so approximate this way */
                class CDummyCmdUI : public CCmdUI
                {
                    void Enable(BOOL) override {}
                    void SetCheck(int nCheck = 1) override {}   // 0, 1 or 2 (indeterminate)
                };
                CDummyCmdUI dummy;
                return RelayOnCmdMsg(dest, nID, CN_UPDATE_COMMAND_UI, &dummy, nullptr);
            }
            wxCommandEvent event(wxEVT_MENU, CB::ToWxID(nID));
            return dest.ProcessEvent(event);
        }
        case CN_UPDATE_COMMAND_UI:
        {
            CCmdUI& pCmdUI = CheckedDeref(static_cast<CCmdUI*>(pExtra));
            wxUpdateUIEvent event(CB::ToWxID(nID));
            event.Allow3rdState();
#if !defined(GPLAY)
            CColorCmdUI* colorCmdUI = dynamic_cast<CColorCmdUI*>(&pCmdUI);
            if (colorCmdUI)
            {
                event.SetClientData(colorCmdUI);
            }
#endif
            bool retval = dest.ProcessEvent(event);
            if (retval && moreHandlers &&
                !(event.GetSetEnabled() && event.GetEnabled()))
            {
                retval = false;
            }
            if (retval)
            {
                /* enable the menu, even if the item isn't
                    (this handles the image tool menu when
                    the small bmp is selected) */
                if (pCmdUI.m_pSubMenu != NULL)
                {
                    pCmdUI.m_pMenu->EnableMenuItem(pCmdUI.m_nIndex,
                        MF_BYPOSITION | MF_ENABLED);
                }
                if (event.GetSetEnabled())
                {
                    pCmdUI.Enable(event.GetEnabled());
                    if (moreHandlers && !event.GetEnabled())
                    {
                        return false;
                    }
                }
                if (event.GetSetChecked())
                {
                    switch (event.Get3StateValue())
                    {
                        case wxCHK_UNCHECKED:
                            pCmdUI.SetCheck(0);
                            break;
                        case wxCHK_CHECKED:
                            pCmdUI.SetCheck(1);
                            break;
                        case wxCHK_UNDETERMINED:
                            pCmdUI.SetCheck(2);
                            break;
                        default:
                            wxASSERT(!"impossible value");
                    }
                }
                if (event.GetSetText())
                {
                    pCmdUI.SetText(event.GetText());
                }
            }
            return retval;
        }
        default:
            return false;
    }
}

namespace CB
{
    int ToMFCID(int wxId)
    {
        static const std::map<int, int> ids = {
#if !defined(GPLAY)
            { XRCID("ID_IMAGE_DISCARD"), ID_IMAGE_DISCARD },
            { XRCID("ID_IMAGE_UPDATE"), ID_IMAGE_UPDATE },
            { XRCID("ID_STICKY_DRAWTOOLS"), ID_STICKY_DRAWTOOLS },
            { XRCID("ID_TOOLS_RESIZETILE"), ID_TOOLS_RESIZETILE },
            { XRCID("ID_TOOLS_ROT90"), ID_TOOLS_ROT90 },
            { XRCID("ID_TOOLS_ROT180"), ID_TOOLS_ROT180 },
            { XRCID("ID_TOOLS_ROT270"), ID_TOOLS_ROT270 },
#else
            { XRCID("ID_ACT_TURNOVER"), ID_ACT_TURNOVER },
            { XRCID("ID_ACT_TURNOVER_PREV"), ID_ACT_TURNOVER_PREV },
            { XRCID("ID_ACT_TURNOVER_RANDOM"), ID_ACT_TURNOVER_RANDOM },
            { XRCID("ID_ACT_TURNOVER_SELECT"), ID_ACT_TURNOVER_SELECT },
            { XRCID("ID_EDIT_CREATE_GEOMORPHIC"), ID_EDIT_CREATE_GEOMORPHIC },
            { XRCID("ID_EDIT_CREATETRAY"), ID_EDIT_CREATETRAY },
            { XRCID("ID_EDIT_SELECTBOARDS"), ID_EDIT_SELECTBOARDS },
            { XRCID("ID_EDIT_SELECTGAMEPIECES"), ID_EDIT_SELECTGAMEPIECES },
            { XRCID("ID_PPROJITEM_DELETE"), ID_PPROJITEM_DELETE },
            { XRCID("ID_PPROJITEM_EDIT"), ID_PPROJITEM_EDIT },
            { XRCID("ID_PPROJITEM_PROPERTIES"), ID_PPROJITEM_PROPERTIES },
            { XRCID("ID_PPROJITEM_VIEW"), ID_PPROJITEM_VIEW },
#endif
        };
        auto it = ids.find(wxId);
        if (it != ids.end())
        {
            return it->second;
        }
        else
        {
            return 0;
        }
    }
}

bool CB::RelayProcessEvent(CCmdTarget& dest,
                            wxEvent& event)
{
    if (event.GetEventType() == wxEVT_MENU)
    {
        wxCommandEvent& cmdEvent = dynamic_cast<wxCommandEvent&>(event);
        if (int mfcId = ToMFCID(cmdEvent.GetId()))
        {
            return dest.OnCmdMsg(mfcId, CN_COMMAND, nullptr, nullptr);
        }
    }
    else if (event.GetEventType() == wxEVT_UPDATE_UI)
    {
        wxUpdateUIEvent& uuiEvent = dynamic_cast<wxUpdateUIEvent&>(event);
        if (int mfcId = ToMFCID(uuiEvent.GetId()))
        {
            class Adapter : public CCmdUI
            {
            public:
                Adapter(wxUpdateUIEvent& e) : wxUUIEvent(e) {}
                void Enable(BOOL bOn = TRUE) override
                {
                    wxUUIEvent.Enable(bOn);
                }
                void SetCheck(int nCheck = 1) override   // 0, 1 or 2 (indeterminate)
                {
                    switch (nCheck)
                    {
                        case 0:
                            wxUUIEvent.Check(false);
                            break;
                        case 1:
                            wxUUIEvent.Check(true);
                            break;
                        case 2:
                            wxASSERT(!"untested code");
                            wxUUIEvent.Set3StateValue(wxCHK_UNDETERMINED);
                            break;
                        default:
                            wxASSERT(!"unknown value");
                    }
                }
                void SetRadio(BOOL bOn = TRUE) override
                {
                    wxASSERT(!"not implemented");
                }
                void SetText(LPCTSTR lpszText) override
                {
                    wxUUIEvent.SetText(lpszText);
                }
            private:
                wxUpdateUIEvent& wxUUIEvent;
            };
            Adapter cmdui(uuiEvent);
            if (dest.OnCmdMsg(mfcId, CN_UPDATE_COMMAND_UI, &cmdui, nullptr))
            {
                return true;
            }
        }
    }

    return false;
}

int CB::GetMouseButtons(const wxMouseState& event)
{
    int retval = 0;
    retval |= event.LeftIsDown() ? wxMOUSE_BTN_LEFT : 0;
    retval |= event.MiddleIsDown() ? wxMOUSE_BTN_MIDDLE : 0;
    retval |= event.RightIsDown() ? wxMOUSE_BTN_RIGHT : 0;
    retval |= event.Aux1IsDown() ? wxMOUSE_BTN_AUX1 : 0;
    retval |= event.Aux2IsDown() ? wxMOUSE_BTN_AUX2 : 0;
    return retval;
}

wxDocTemplate& CB::FindDocTemplateByView(const wxClassInfo& classInfo)
{
    wxDocManager& docMgr = CheckedDeref(wxDocManager::GetDocumentManager());
    wxList& templates = docMgr.GetTemplates();
    for (auto it = templates.begin() ; it != templates.end() ; ++it)
    {
        wxDocTemplate& templ = dynamic_cast<wxDocTemplate&>(**it);
        if (templ.GetViewClassInfo() == &classInfo)
        {
            return templ;
        }
    }

    AfxThrowInvalidArgException();
}

wxBEGIN_EVENT_TABLE(CB::AuiToolBar, wxAuiToolBar)
    EVT_AUITOOLBAR_TOOL_DROPDOWN(wxID_ANY, OnDropdown)
wxEND_EVENT_TABLE()

CB::AuiToolBar::AuiToolBar(wxWindow& parent, const ToolArgs(&toolArgs)[], size_t count, unsigned bmapID) :
        wxAuiToolBar(&parent)
{
    wxBitmap tools(std::format("#{}", bmapID),
                    wxBITMAP_TYPE_BMP_RESOURCE);
    int separators = 0;
    for (int i = 0 ; i < value_preserving_cast<int>(count) ; ++i)
    {
        int id = toolArgs[i].xrcId;
        if (id != wxID_SEPARATOR)
        {
            CB::string str = CB::string::LoadString(toolArgs[i].stringId);
            std::vector<wxString> tokens;
            wxStringTokenizer tokenizer(str, "\n");
            while (tokenizer.HasMoreTokens())
            {
                tokens.push_back(tokenizer.GetNextToken());
            }
            if (tokens.size() == size_t(1))
            {
                tokens.push_back(wxEmptyString);
            }
            wxASSERT(tokens.size() == size_t(2));
            wxBitmap tool = tools.GetSubBitmap(wxRect(wxPoint(16*(i - separators), 0),
                                                wxSize(16, 16)));
            AddTool(id,
                    wxEmptyString,
                    tool,
                    wxNullBitmap,
                    toolArgs[i].kind,
                    tokens.back(),
                    tokens.front(),
                    nullptr);
        }
        else
        {
            ++separators;
            AddSeparator();
        }
    }
    wxASSERT(tools.GetSize() == wxSize(
        value_preserving_cast<int>(size_t(16) * (count - value_preserving_cast<size_t>(separators))), 16));
    Realize();
}

// see wxToolBar::SetDropdownMenu()
bool CB::AuiToolBar::SetDropdownMenu(int id, OwnerPtr<wxMenu> menu)
{
    wxAuiToolBarItem* barItem = FindTool(id);
    if (!barItem)
    {
        return false;
    }
    dropdownMenus.emplace(id, std::move(menu));
    barItem->SetHasDropDown(true);
    return true;
}

void CB::AuiToolBar::OnDropdown(wxAuiToolBarEvent& event)
{
    if (event.IsDropDownClicked())
    {
        wxAuiToolBarItem& barItem = CheckedDeref(FindTool(event.GetId()));
        class SetSticky
        {
        public:
            SetSticky(wxAuiToolBarItem& i) :
                item(i)
            {
                item.SetSticky(true);
            }
            ~SetSticky()
            {
                item.SetSticky(false);
            }
        private:
            wxAuiToolBarItem& item;
        } setSticky(barItem);
        // line up our menu with the button
        wxRect rect = barItem.GetSizerItem()->GetRect();
        wxPoint pt = ClientToScreen(rect.GetBottomLeft());
        pt = ScreenToClient(pt);
        auto it = dropdownMenus.find(event.GetId());
        wxASSERT(it != dropdownMenus.end());
        PopupMenu(&*it->second, pt);
    }
    else
    {
        event.Skip();
    }
}

wxBEGIN_EVENT_TABLE(CB::StatusBar, wxStatusBar)
    EVT_IDLE(OnIdle)
    EVT_UPDATE_UI(wxID_SEPARATOR, OnUpdateUI)
    EVT_UPDATE_UI(ID_INDICATOR_CAPS, OnUpdateUI)
    EVT_UPDATE_UI(ID_INDICATOR_NUM, OnUpdateUI)
wxEND_EVENT_TABLE()

void CB::StatusBar::SetIndicators(
                                const int (&ids)[],
                                size_t count)
{
    wxASSERT(value_preserving_cast<size_t>(GetFieldsCount()) == count);
    indicators.resize(count);

    wxInfoDC dc(this);
    std::vector<int> widths(count);
    for (size_t i = size_t(0) ; i < count ; ++i)
    {
        indicators[i] = ids[value_preserving_cast<ptrdiff_t>(i)];
        if (indicators[i] != wxID_SEPARATOR)
        {
            CB::string s = CB::string::LoadString(indicators[i]);
            widths[i] = dc.GetTextExtent(s).x;
            SetStatusText(s, value_preserving_cast<int>(i));
        }
        else
        {
            widths[i] = -1;
        }
    }
    SetStatusWidths(value_preserving_cast<int>(widths.size()), widths.data());
}

void CB::StatusBar::OnIdle(wxIdleEvent& WXUNUSED(event))
{
    // represent disabled fields as ""
    // use the status field stacks to remember enabled value
    for (int i = 0 ; i < GetFieldsCount() ; ++i)
    {
        wxUpdateUIEvent uievent(indicators[value_preserving_cast<size_t>(i)]);
        bool rc = ProcessWindowEvent(uievent);
        wxASSERT(rc == !uievent.GetSkipped());
        if (rc)
        {
            bool wasEnabled = !GetStatusText(i).empty();
            if (uievent.GetSetText())
            {
                // reserve "" for disabled fields
                wxString s = uievent.GetText();
                if (s.empty())
                {
                    s = wxString("\0", 1);
                }
                SetStatusText(s, i);
            }
            if (uievent.GetSetEnabled())
            {
                if (wasEnabled && !uievent.GetEnabled())
                {
                    PushStatusText(wxEmptyString, i);
                }
                else if (!wasEnabled && uievent.GetEnabled())
                {
                    PopStatusText(i);
                }
            }
        }
    }
}

void CB::StatusBar::OnUpdateUI(wxUpdateUIEvent& event)
{
    if (event.GetId() == ID_INDICATOR_CAPS)
    {
        event.Enable(wxGetKeyState(WXK_CAPITAL));
    }
    else if (event.GetId() == ID_INDICATOR_NUM)
    {
        event.Enable(wxGetKeyState(WXK_NUMLOCK));
    }
    else
    {
        event.Skip();
    }
}

CB::StatusBar& CB::AuiMDIParentFrame::CreateStatusBar(
                                const int (&ids)[],
                                size_t count)
{
    wxStatusBar* psb = wxAuiMDIParentFrame::CreateStatusBar(value_preserving_cast<int>(count));
    wxStatusBar& sb = CheckedDeref(psb);
    CB::StatusBar& retval = dynamic_cast<CB::StatusBar&>(sb);
    retval.SetIndicators(ids, count);
    return retval;
}

CB::StatusBar* CB::AuiMDIParentFrame::OnCreateStatusBar(int number,
                                            long style,
                                            wxWindowID id,
                                            const wxString& name)
{
    CB::StatusBar* statusBar = new CB::StatusBar(this, id, style, "CB::" + name);

    statusBar->SetFieldsCount(number);

    return statusBar;
}

CB::DocChildFrame::DocChildFrame(wxDocument& doc,
                                    wxView& view,
                                    AuiMDIParentFrame& parent,
                                    const wxString& title,
                                    wxIcon icon,
                                    const wxString& menuName)
{
    if (!Create(doc, view, parent, title, icon, menuName))
    {
        AfxThrowMemoryException();
    }
}

bool CB::DocChildFrame::Create(wxDocument& doc,
                                    wxView& view,
                                    AuiMDIParentFrame& parent,
                                    const wxString& title,
                                    wxIcon icon,
                                    const wxString& menuName)
{
    if (!BASE::Create(&doc, &view, &parent, wxID_ANY, title))
    {
        return false;
    }
    SetIcon(icon);
    /* KLUDGE:  giving each frame its own menu
        seems to avoid crashes on process close */
    if (!wxXmlResource::Get()->LoadMenuBar(this, menuName))
    {
        return false;
    }
    fileHistoryRAII.emplace(*this);
    return true;
}

CB::DocChildFrame::FileHistoryRAII::FileHistoryRAII(DocChildFrame& f) :
    frame(f)
{
    wxMenuBar& menubar = CheckedDeref(frame.GetMenuBar());
    wxMenu& menuFile = CheckedDeref(menubar.GetMenu(size_t(0)));
    wxDocManager& docMgr = CheckedDeref(wxDocManager::GetDocumentManager());
    docMgr.FileHistoryUseMenu(&menuFile);
    docMgr.FileHistoryAddFilesToMenu(&menuFile);
    /*KLUDGE:  MRU menu items don't always respect
                wxFileHistoryMenuPathStyle without this */
    wxFileHistory& fileHist = CheckedDeref(docMgr.GetFileHistory());
    wxFileHistoryMenuPathStyle style = fileHist.GetMenuPathStyle();
    wxFileHistoryMenuPathStyle tempStyle = style == wxFH_PATH_SHOW_IF_DIFFERENT ?
                                                wxFH_PATH_SHOW_NEVER
                                            :
                                                wxFH_PATH_SHOW_IF_DIFFERENT;
    fileHist.SetMenuPathStyle(tempStyle);
    fileHist.SetMenuPathStyle(style);
}

CB::DocChildFrame::FileHistoryRAII::~FileHistoryRAII()
{
    wxMenuBar& menubar = CheckedDeref(frame.GetMenuBar());
    wxMenu& menuFile = CheckedDeref(menubar.GetMenu(size_t(0)));
    wxDocManager& docMgr = CheckedDeref(wxDocManager::GetDocumentManager());
    docMgr.FileHistoryRemoveMenu(&menuFile);
}

#if defined(GPLAY)
    #include "VwPbrd.h"
#endif
CB::string CB::ToString(const wxWindow& o)
{
#if defined(GPLAY)
    if (dynamic_cast<const CPlayBoardView*>(&o))
    {
        return std::format("{}", static_cast<const CPlayBoardView&>(o));
    }
    else
#endif
    {
        return std::format("{}", static_cast<const wxObject&>(o));
    }
}

#if 0
extern "C" __declspec(dllimport) wxString (*CB_GetTypeName)(HWND hwnd);
namespace {
    class GetTypeName
    {
    public:
        static wxString F(HWND hwnd)
        {
            CWnd* cw = CWnd::FromHandle(hwnd);
            if (cw && typeid(*cw) != typeid(CWnd))
            {
                return typeid(*cw).name();
            }
            extern WXDLLIMPEXP_CORE wxWindow* wxFindWinFromHandle(HWND hwnd);
            wxWindow* wxw = wxFindWinFromHandle(hwnd);
            if (wxw)
            {
                return typeid(*wxw).name();
            }
            return "(unknown)";
        }
        GetTypeName()
        {
            CB_GetTypeName = &F;
        }
    } setGetTypeName;
}
#endif

namespace CB
{
    template<typename T>
    wxOutputStream& operator<<(wxOutputStream& s, T v)
    {
        s.WriteAll(&v, sizeof(v));
        return s;
    }

    template<>
    wxOutputStream& operator<<(wxOutputStream& s, bool v)
    {
        uint8_t v2(v);
        return s << v2;
    }

    template<typename T>
    wxInputStream& operator>>(wxInputStream& s, T& v)
    {
        s.ReadAll(&v, sizeof(v));
        return s;
    }

    template<>
    wxInputStream& operator>>(wxInputStream& s, bool& v)
    {
        uint8_t v2(v);
        s >> v2;
        v = v2;
        return s;
    }

#pragma push_macro("CMemFile")
#undef CMemFile
    OwnerPtr<CFile> NewFile(const wxStreamBase& s)
    {
        if (dynamic_cast<const wxMemoryInputStream*>(&s))
        {
            const wxMemoryInputStream& s2 = static_cast<const wxMemoryInputStream&>(s);
            wxStreamBuffer& buf = CheckedDeref(s2.GetInputStreamBuffer());
            return MakeOwner<CMemFile>(static_cast<BYTE*>(buf.GetBufferStart()), value_preserving_cast<UINT>(buf.GetBufferSize()));
        }
        else if (dynamic_cast<const wxMemoryOutputStream*>(&s))
        {
            return MakeOwner<CMemFile>();
        }
        else if (dynamic_cast<const wxFFileInputStream*>(&s))
        {
            CB::string filename = static_cast<const wxFFileInputStream&>(s).GetFile()->GetName();
            OwnerPtr<CMirrorFile> pFile = MakeOwner<MirrorFile>();
            if (!pFile->Open(filename, CFile::modeRead | CFile::shareDenyWrite))
            {
                wxASSERT(!"open failed");
                AfxThrowFileException(CFileException::genericException, GetLastError(), filename);
            }
            return pFile;
        }
        else if (dynamic_cast<const CB::TempFFileOutputStream*>(&s))
        {
            CB::string filename = static_cast<const CB::TempFFileOutputStream&>(s).GetFilePath() + ".mfc";
            OwnerPtr<CMirrorFile> pFile = MakeOwner<MirrorFile>();
            if (!pFile->Open(filename, CFile::modeCreate | CFile::modeWrite | CFile::shareDenyWrite))
            {
                wxASSERT(!"open failed");
                AfxThrowFileException(/*CFileException::genericException*/CFileException::ErrnoToException(errno), GetLastError(), filename);
            }
            return pFile;
        }
        else
        {
            CbThrowBadCastException();
        }
    }

    Archive::Archive(CGamDoc& doc, wxInputStream& pFile, unsigned nMode) :
        m_pDocument(&doc),
        mode(nMode | load),
        mfcArchiveFile(NewFile(pFile)),
        mfcArchive(&*mfcArchiveFile, nMode | decltype(mfcArchive)::load)
    {
        wxIStreamImpl = &pFile;
    }

    Archive::Archive(CGamDoc& doc, wxOutputStream& pFile, unsigned nMode) :
        m_pDocument(&doc),
        mode(nMode),
        mfcArchiveFile(NewFile(pFile)),
        mfcArchive(&*mfcArchiveFile, nMode | decltype(mfcArchive)::store)
    {
        wxOStreamImpl = &pFile;
    }

    Archive::~Archive()
    {
        if (Stream() && !(mode & bNoFlushOnDelete))
        {
            Close();
        }
        if (HANDLE(*mfcArchiveFile) != INVALID_HANDLE_VALUE)
        {
            mfcArchiveFile->Abort();
        }
    }

    wxString Archive::GetFilePath() const
    {
        return CB::string(mfcArchive.GetFile()->GetFilePath());
    }

    uint64_t Archive::Tell() const
    {
        /* unfortunately, Flush() is non-const,
            but this should be removed soon */
        // ensure GetPosition() is current
        const_cast<decltype(mfcArchive)&>(mfcArchive).Flush();
        ULONGLONG retval = mfcArchive.GetFile()->GetPosition();
        if (IsStoring())
        {
            wxASSERT(value_preserving_cast<uint64_t>(CheckedDeref(OStream()).TellO()) == retval);
        }
        else
        {
            wxASSERT(value_preserving_cast<uint64_t>(CheckedDeref(IStream()).TellI()) == retval);
        }
        return value_preserving_cast<uint64_t>(retval);
    }

    void Archive::Seek(uint64_t pos, wxSeekMode wxMode)
    {
        CFile::SeekPosition mfcMode;
        switch (wxMode)
        {
            case wxFromStart:
                mfcMode = CFile::begin;
                break;
            case wxFromCurrent:
                mfcMode = CFile::current;
                break;
            case wxFromEnd:
                mfcMode = CFile::end;
                break;
            default:
                wxASSERT(!"bad mode");
                return;
        }
        /* drop read-buffered data since next read
            will be at a different file offset,
            and write data at current file pointer before
            changing it */
        mfcArchive.Flush();
        mfcArchive.GetFile()->Seek(value_preserving_cast<LONGLONG>(pos), mfcMode);
        if (IsStoring())
        {
            CheckedDeref(OStream()).SeekO(value_preserving_cast<wxFileOffset>(pos), wxMode);
        }
        else
        {
            CheckedDeref(IStream()).SeekI(value_preserving_cast<wxFileOffset>(pos), wxMode);
        }
    }

    size_t Archive::Read(void* lpBuf, size_t nMax)
    {
        if (IsStoring())
        {
            AfxThrowArchiveException(CArchiveException::writeOnly, GetFilePath());
        }
        size_t retval = mfcArchive.Read(lpBuf, value_preserving_cast<UINT>(nMax));
        if (nMax)
        {
            std::vector<byte> buf(nMax);
            CheckedDeref(IStream()).Read(buf.data(), buf.size());
            wxASSERT(IStream()->LastRead() == retval &&
                        memcmp(lpBuf, buf.data(), retval) == 0);
        }
        return retval;
    }

    void Archive::EnsureRead(void* lpBuf, size_t nCount)
    {
        if (IsStoring())
        {
            AfxThrowArchiveException(CArchiveException::writeOnly, GetFilePath());
        }
        mfcArchive.EnsureRead(lpBuf, value_preserving_cast<UINT>(nCount));
        std::vector<byte> buf(nCount);
        CB_VERIFY(CheckedDeref(IStream()).ReadAll(buf.data(), buf.size()) &&
                    memcmp(lpBuf, buf.data(), buf.size()) == 0);
    }

    void Archive::Write(const void* lpBuf, size_t nMax)
    {
        if (!IsStoring())
        {
            AfxThrowArchiveException(CArchiveException::readOnly, GetFilePath());
        }
        mfcArchive.Write(lpBuf, value_preserving_cast<UINT>(nMax));
        if (nMax)
        {
            CB_VERIFY(CheckedDeref(OStream()).WriteAll(lpBuf, nMax));
        }
    }

    void Archive::Close()
    {
        mfcArchive.Close();
        if (IsStoring())
        {
            const std::vector<byte> mfcData = [this]()
            {
                const CB::string mirrorPath = [this]() -> CB::string
                {
                    MirrorFile* mirror = dynamic_cast<MirrorFile*>(&*mfcArchiveFile);
                    if (!mirror)
                    {
                        return ""_cbstring;
                    }
                    const CB::string mirrorPath = mirror->GetMirrorPath();
                    if (!mirrorPath.empty())
                    {
                        return mirrorPath;
                    }
                    return mirror->GetFilePath();
                }();
                if (!mirrorPath.empty())
                {
                    wxFile file(mirrorPath);
                    std::vector<byte> retval(value_preserving_cast<size_t>(file.Length()));
                    CB_VERIFY(value_preserving_cast<size_t>(file.Read(retval.data(), retval.size())) == retval.size());
                    return retval;
                }
                else
                {
                    CMemFile& file = CheckedDeref(dynamic_cast<CMemFile*>(&*mfcArchiveFile));
                    file.SeekToBegin();
                    ULONGLONG len = file.GetLength();
                    void* fileStart;
                    void* fileMax;
                    const UINT rc = file.GetBufferPtr(CMemFile::bufferRead, value_preserving_cast<UINT>(len), &fileStart, &fileMax);
                    wxASSERT(rc == len && uintptr_t(fileMax) - uintptr_t(fileStart) == len);
                    std::vector<byte> retval(value_preserving_cast<size_t>(len));
                    memcpy(retval.data(), fileStart, retval.size());
                    return retval;
                }
            }();

            const std::vector<byte> testWxData = [this]()
            {
                const CB::string path = mfcArchiveFile->GetFilePath();
                if (!path.empty())
                {
                    /* we don't have access to temp file path,
                        so Close() to move the data to the path
                        we know */
                    TempFFileOutputStream& tempFileStream = CheckedDeref(dynamic_cast<TempFFileOutputStream*>(&*wxOStreamImpl));
                    tempFileStream.Close();
                    wxFile file(/*path - ".mfc"*/path.substr(0, path.w_size() - 4));
                    std::vector<byte> retval(value_preserving_cast<size_t>(file.Length()));
                    CB_VERIFY(value_preserving_cast<size_t>(file.Read(retval.data(), retval.size())) == retval.size());
                    return retval;
                }
                else
                {
                    wxMemoryOutputStream& memStream = CheckedDeref(dynamic_cast<wxMemoryOutputStream*>(OStream()));
                    std::vector<byte> retval(memStream.GetSize());
                    if (!retval.empty())
                    {
                        CB_VERIFY(memStream.CopyTo(retval.data(), retval.size()) == retval.size());
                    }
                    return retval;
                }
            }();
            wxASSERT(mfcData.size() == testWxData.size() &&
                        memcmp(mfcData.data(), testWxData.data(), testWxData.size()) == 0);

            wxOStreamImpl = nullptr;
        }
        else
        {
            wxIStreamImpl = nullptr;
        }
        mfcArchiveFile->Close();
    }
#pragma pop_macro("CMemFile")

    Archive& Archive::operator<<(bool v)
    {
        if (!IsStoring())
        {
            AfxThrowArchiveException(CArchiveException::readOnly, GetFilePath());
        }
        mfcArchive << v;
        CheckedDeref(OStream()) << v;
        return *this;
    }

    Archive& Archive::operator>>(bool& v)
    {
        if (IsStoring())
        {
            AfxThrowArchiveException(CArchiveException::writeOnly, GetFilePath());
        }
        mfcArchive >> v;
        std::remove_reference_t<decltype(v)> test;
        CheckedDeref(IStream()) >> test;
        wxASSERT(test == v);
        return *this;
    }

    Archive& Archive::operator<<(unsigned char v)
    {
        if (!IsStoring())
        {
            AfxThrowArchiveException(CArchiveException::readOnly, GetFilePath());
        }
        mfcArchive << v;
        CheckedDeref(OStream()) << v;
        return *this;
    }

    Archive& Archive::operator>>(unsigned char& v)
    {
        if (IsStoring())
        {
            AfxThrowArchiveException(CArchiveException::writeOnly, GetFilePath());
        }
        mfcArchive >> v;
        std::remove_reference_t<decltype(v)> test;
        CheckedDeref(IStream()) >> test;
        wxASSERT(test == v);
        return *this;
    }

    Archive& Archive::operator<<(int16_t v)
    {
        if (!IsStoring())
        {
            AfxThrowArchiveException(CArchiveException::readOnly, GetFilePath());
        }
        mfcArchive << v;
        CheckedDeref(OStream()) << v;
        return *this;
    }

    Archive& Archive::operator>>(int16_t& v)
    {
        if (IsStoring())
        {
            AfxThrowArchiveException(CArchiveException::writeOnly, GetFilePath());
        }
        mfcArchive >> v;
        std::remove_reference_t<decltype(v)> test;
        CheckedDeref(IStream()) >> test;
        wxASSERT(test == v);
        return *this;
    }

    Archive& Archive::operator<<(uint16_t v)
    {
        if (!IsStoring())
        {
            AfxThrowArchiveException(CArchiveException::readOnly, GetFilePath());
        }
        mfcArchive << v;
        CheckedDeref(OStream()) << v;
        return *this;
    }

    Archive& Archive::operator>>(uint16_t& v)
    {
        if (IsStoring())
        {
            AfxThrowArchiveException(CArchiveException::writeOnly, GetFilePath());
        }
        mfcArchive >> v;
        std::remove_reference_t<decltype(v)> test;
        CheckedDeref(IStream()) >> test;
        wxASSERT(test == v);
        return *this;
    }

    Archive& Archive::operator<<(int32_t v)
    {
        if (!IsStoring())
        {
            AfxThrowArchiveException(CArchiveException::readOnly, GetFilePath());
        }
        mfcArchive << v;
        CheckedDeref(OStream()) << v;
        return *this;
    }

    Archive& Archive::operator>>(int32_t& v)
    {
        if (IsStoring())
        {
            AfxThrowArchiveException(CArchiveException::writeOnly, GetFilePath());
        }
        mfcArchive >> v;
        std::remove_reference_t<decltype(v)> test;
        CheckedDeref(IStream()) >> test;
        wxASSERT(test == v);
        return *this;
    }

    Archive& Archive::operator<<(uint32_t v)
    {
        if (!IsStoring())
        {
            AfxThrowArchiveException(CArchiveException::readOnly, GetFilePath());
        }
        mfcArchive << v;
        CheckedDeref(OStream()) << v;
        return *this;
    }

    Archive& Archive::operator>>(uint32_t& v)
    {
        if (IsStoring())
        {
            AfxThrowArchiveException(CArchiveException::writeOnly, GetFilePath());
        }
        mfcArchive >> v;
        std::remove_reference_t<decltype(v)> test;
        CheckedDeref(IStream()) >> test;
        wxASSERT(test == v);
        return *this;
    }

    Archive& Archive::operator<<(int64_t v)
    {
        if (!IsStoring())
        {
            AfxThrowArchiveException(CArchiveException::readOnly, GetFilePath());
        }
        mfcArchive << v;
        CheckedDeref(OStream()) << v;
        return *this;
    }

    Archive& Archive::operator>>(int64_t& v)
    {
        if (IsStoring())
        {
            AfxThrowArchiveException(CArchiveException::writeOnly, GetFilePath());
        }
        mfcArchive >> v;
        std::remove_reference_t<decltype(v)> test;
        CheckedDeref(IStream()) >> test;
        wxASSERT(test == v);
        return *this;
    }

    Archive& Archive::operator<<(uint64_t v)
    {
        if (!IsStoring())
        {
            AfxThrowArchiveException(CArchiveException::readOnly, GetFilePath());
        }
        mfcArchive << v;
        CheckedDeref(OStream()) << v;
        return *this;
    }

    Archive& Archive::operator>>(uint64_t& v)
    {
        if (IsStoring())
        {
            AfxThrowArchiveException(CArchiveException::writeOnly, GetFilePath());
        }
        mfcArchive >> v;
        std::remove_reference_t<decltype(v)> test;
        CheckedDeref(IStream()) >> test;
        wxASSERT(test == v);
        return *this;
    }

    const wxStreamBase* Archive::Stream() const
    {
        if (IsStoring())
        {
            return OStream();
        }
        else
        {
            return IStream();
        }
    }

    const wxInputStream* Archive::IStream() const
    {
        if (IsStoring())
        {
            AfxThrowArchiveException(CArchiveException::writeOnly, GetFilePath());
        }
        return wxIStreamImpl;
    }

    const wxOutputStream* Archive::OStream() const
    {
        if (!IsStoring())
        {
            AfxThrowArchiveException(CArchiveException::readOnly, GetFilePath());
        }
        return wxOStreamImpl;
    }
}
