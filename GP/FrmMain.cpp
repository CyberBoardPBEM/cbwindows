// FrmMain.cpp : implementation of the CMainFrame class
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
#include    "GamDoc.h"
#include    "Gp.h"
#include    "GdiTools.h"
#include    "FrmMain.h"
#include    "LibMfc.h"
#include    "FrmDock.h"
#include    "PalReadMsg.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

/////////////////////////////////////////////////////////////////////////////
// CMainFrame

wxBEGIN_EVENT_TABLE(CMainFrame, CMainFrame::BASE)
#if 0
    ON_WM_CREATE()
    ON_UPDATE_COMMAND_UI(ID_VIEW_SNAPGRID, OnUpdateDisable)
    ON_WM_HELPINFO()
    ON_COMMAND(ID_HELP_INDEX, OnHelpIndex)
#endif
    EVT_CLOSE(OnClose)
    EVT_UPDATE_UI(ID_INDICATOR_CELLNUM, OnUpdateDisable)
    EVT_UPDATE_UI(ID_INDICATOR_COMPMOVE, OnUpdateDisable)
#if 0
    ON_UPDATE_COMMAND_UI(ID_ACT_ROTATE_0, OnUpdateDisable)
    ON_UPDATE_COMMAND_UI(ID_MRKGROUP_FIRST, OnUpdateDisable)
    ON_UPDATE_COMMAND_UI(ID_ACT_TURNOVER, OnUpdateDisable)
    ON_COMMAND(IDW_MARK_PALETTE, OnToggleMarkPalette)
    ON_COMMAND(IDW_TRAY_PALETTEA, OnToggleTrayPaletteA)
    ON_COMMAND(IDW_TRAY_PALETTEB, OnToggleTrayPaletteB)
    ON_COMMAND(IDW_MESSAGE_WINDOW, OnToggleMessagePalette)
    ON_COMMAND(ID_HELP_FINDER, CMDIFrameWndEx::OnHelpFinder)
    ON_COMMAND(ID_HELP, CMDIFrameWndEx::OnHelp)
    ON_COMMAND(ID_CONTEXT_HELP, CMDIFrameWndEx::OnContextHelp)
    ON_MESSAGE(WM_MESSAGEBOX, OnMessageBox)
    ON_MESSAGE(WM_DDE_EXECUTE, OnDDEExecute)
#endif
    EVT_MENU(XRCID("ID_WINDOW_TILE_HORZ"), OnTile)
    EVT_MENU(XRCID("ID_WINDOW_TILE_VERT"), OnTile)
    EVT_UPDATE_UI(XRCID("ID_WINDOW_TILE_HORZ"), OnUpdateTile)
    EVT_UPDATE_UI(XRCID("ID_WINDOW_TILE_VERT"), OnUpdateTile)
    EVT_UPDATE_UI(wxID_EXIT, OnUpdateEnable)
    EVT_UPDATE_UI_RANGE(wxID_FILE1, wxID_FILE9, OnUpdateEnable)
    EVT_MENU(XRCID("ID_VIEW_STATUS_BAR"), OnViewStatusBar)
    EVT_UPDATE_UI(XRCID("ID_VIEW_STATUS_BAR"), OnUpdateViewStatusBar)
    EVT_AUI_PANE_CLOSE(OnPaneClose)
    EVT_IDLE(OnIdle)
wxEND_EVENT_TABLE()

/////////////////////////////////////////////////////////////////////////////
// IDs used to initialize control bars

static const int indicators[] =
{
    value_preserving_cast<int>(wxID_SEPARATOR),               // status line indicator
    /* N.B.:  do not use XRCID with these because they are
        also string identifiers in .rc */
    ID_INDICATOR_CAPS,
    ID_INDICATOR_NUM,
    ID_INDICATOR_COMPMOVE,
    ID_INDICATOR_CELLNUM,
};

static UINT toolbars[] =
{
    IDR_GP_MAINFRAME,
    IDR_TBAR_VIEW,
    IDR_TBAR_MOVE,
    IDR_TBAR_PLAYBACK
};

/////////////////////////////////////////////////////////////////////////////

static const CB::string szSectControlBars = "ControlBars";

/////////////////////////////////////////////////////////////////////////////
// CMainFrame construction/destruction

CMainFrame::CMainFrame() :
    BASE(wxDocManager::GetDocumentManager(),
            nullptr, wxID_ANY,
            wxTheApp->GetAppDisplayName()),
    CB::FreezeUntilIdleMixin(static_cast<wxWindow&>(*this)),
    m_wndMessage(new CReadMsgWnd),
    m_wndMarkPal(new CDockPalette),
    m_wndTrayPalA(new CDockPalette),
    m_wndTrayPalB(new CDockPalette)
{
    auiManager.SetManagedWindow(this);
    SetIcon(wxIcon(std::format("#{}", IDR_GP_MAINFRAME)));
    GetClientWindow()->SetWindowStyleFlag(
                            GetClientWindow()->GetWindowStyleFlag() |
                            wxAUI_NB_WINDOWLIST_BUTTON);

    wxMenuBar& menubar = CheckedDeref(wxXmlResource::Get()->LoadMenuBar(this, "IDR_GP_MAINFRAME"_cbstring));
    // mru File menu
    wxMenu& menuFile = CheckedDeref(menubar.GetMenu(size_t(0)));
    wxDocManager& docMgr = CheckedDeref(wxDocManager::GetDocumentManager());
    docMgr.FileHistoryUseMenu(&menuFile);
    docMgr.FileHistoryAddFilesToMenu(&menuFile);

    /* KLUDGE:  wx wants to construct Window menu itself, so we
                can't put Split commands in .xrc */
    wxMenu& wndMenu = CheckedDeref(GetWindowMenu());
    static const struct
    {
        int xrcId;
        CB::string menuString;
        int helpId;
        wxItemKind kind;
    } windowMenuArgs[] = {
        { wxID_SEPARATOR },
        { XRCID("ID_WINDOW_TILE_HORZ"), "Split Tabs &Horizontally"_cbstring, ID_WINDOW_TILE_HORZ, wxITEM_NORMAL },
        { XRCID("ID_WINDOW_TILE_VERT"), "Split Tabs &Vertically"_cbstring, ID_WINDOW_TILE_VERT, wxITEM_NORMAL },
        // TODO:  only show these when a board frame is active
        { wxID_SEPARATOR },
        { XRCID("ID_VIEW_SPLITBOARDROWS"), "Horizontal Split"_cbstring, ID_VIEW_SPLITBOARDROWS, wxITEM_CHECK },
        { XRCID("ID_VIEW_SPLITBOARDCOLS"), "Vertical Split"_cbstring, ID_VIEW_SPLITBOARDCOLS, wxITEM_CHECK },
    };
    for (const auto& arg : windowMenuArgs)
    {
        if (arg.xrcId != wxID_SEPARATOR)
        {
            CB::string str = CB::string::LoadString(arg.helpId);
            std::vector<wxString> tokens;
            wxStringTokenizer tokenizer(str, "\n");
            while (tokenizer.HasMoreTokens())
            {
                tokens.push_back(tokenizer.GetNextToken());
            }
            wxASSERT(!tokens.empty());
            wndMenu.Append(arg.xrcId, arg.menuString, tokens.front(), arg.kind);
        }
        else
        {
            wndMenu.AppendSeparator();
        }
    }

    /* CB3.10 has some commands that aren't on menus,
        so those accelerators need to be added by hand */
    const auto pairs = {
        std::make_pair("Alt+Ctrl+Shift+M", XRCID("ID_DEBUG_MOVELIST")),
        std::make_pair("Alt+Ctrl+Shift+P", XRCID("ID_DEBUG_PIECETABLE")),
    };
    std::vector<wxAcceleratorEntry> entries;
    for (const auto& pair : pairs)
    {
        wxAcceleratorEntry entry;
        entry.FromString(pair.first);
        entry.Set(entry.GetFlags(), entry.GetKeyCode(), pair.second);
        entries.push_back(entry);
    }
    wxAcceleratorTable accel(value_preserving_cast<int>(entries.size()), entries.data());
    SetAcceleratorTable(accel);

    // Build the main window tool bar.
    static const CB::AuiToolBar::ToolArgs standardArgs[] = {
        { wxID_NEW, ID_FILE_NEW },
        { wxID_OPEN, ID_FILE_OPEN },
        { wxID_SAVE, ID_FILE_SAVE },
        { XRCID("ID_FILE_SENDMOVES2FILE"), ID_FILE_SENDMOVES2FILE },
        { XRCID("ID_FILE_LOADMOVES"), ID_FILE_LOADMOVES },
        { wxID_SEPARATOR },
        { wxID_HELP_CONTEXT, ID_CONTEXT_HELP },
    };
    m_wndToolBar = new CB::AuiToolBar(*this,
                                        standardArgs,
                                        IDR_GP_MAINFRAME);
    auiManager.AddPane(&*m_wndToolBar, wxAuiPaneInfo().
                        Name("IDR_GP_MAINFRAME"_cbstring).Caption(CB::string::LoadString(IDS_BARNAME_STANDARD)).
                        ToolbarPane().Top().Layer(2));

    static const CB::AuiToolBar::ToolArgs viewArgs[] = {
        { XRCID("ID_VIEW_TOGGLESCALE"), ID_VIEW_TOGGLESCALE },
        { XRCID("ID_VIEW_PIECES"), ID_VIEW_PIECES, wxITEM_CHECK },
        { wxID_SEPARATOR },
        { XRCID("ID_VIEW_BOARD_ROTATE180"), ID_VIEW_BOARD_ROTATE180, wxITEM_CHECK },
        { wxID_SEPARATOR },
        { XRCID("ID_VIEW_SHOW_TIP_TEXT"), ID_VIEW_SHOW_TIP_TEXT, wxITEM_CHECK },
        { XRCID("ID_VIEW_SHOW_TIP_OWNER"), ID_VIEW_SHOW_TIP_OWNER, wxITEM_CHECK },
        { wxID_SEPARATOR },
        { XRCID("ID_VIEW_TRAYA"), ID_VIEW_TRAYA, wxITEM_CHECK },
        { XRCID("ID_VIEW_TRAYB"), ID_VIEW_TRAYB, wxITEM_CHECK },
        { XRCID("ID_VIEW_MARKERPAL"), ID_VIEW_MARKERPAL, wxITEM_CHECK },
        { wxID_SEPARATOR },
        { XRCID("ID_PBCK_READMESSAGE"), ID_PBCK_READMESSAGE, wxITEM_CHECK },
    };
    m_wndTBarView = new CB::AuiToolBar(*this,
                                        viewArgs,
                                        IDR_TBAR_VIEW);
    auiManager.AddPane(&*m_wndTBarView, wxAuiPaneInfo().
                        Name("IDR_TBAR_VIEW"_cbstring).Caption(CB::string::LoadString(IDS_BARNAME_VIEW)).
                        ToolbarPane().Top().Layer(2));

    static const CB::AuiToolBar::ToolArgs moveArgs[] = {
        { XRCID("ID_FILE_SENDMOVES2FILE"), ID_FILE_SENDMOVES2FILE },
        { XRCID("ID_FILE_DISCARDRECORDING"), ID_FILE_DISCARDRECORDING },
        { wxID_SEPARATOR },
        { XRCID("ID_ACT_COMPOUNDMOVE_BEGIN"), ID_ACT_COMPOUNDMOVE_BEGIN, wxITEM_CHECK },
        { XRCID("ID_ACT_COMPOUNDMOVE_END"), ID_ACT_COMPOUNDMOVE_END },
        { XRCID("ID_ACT_COMPOUNDMOVE_DISCARD"), ID_ACT_COMPOUNDMOVE_DISCARD },
        { wxID_SEPARATOR },
        { XRCID("ID_PTOOL_PLOTMOVE"), ID_PTOOL_PLOTMOVE, wxITEM_CHECK },
        { XRCID("ID_ACT_PLOTDONE"), ID_ACT_PLOTDONE },
        { XRCID("ID_ACT_PLOTDISCARD"), ID_ACT_PLOTDISCARD },
        { wxID_SEPARATOR },
        { XRCID("ID_ACT_DOMESSAGE"), ID_ACT_DOMESSAGE },
        { wxID_SEPARATOR },
        { XRCID("ID_ACTIONS_ROLLDICE"), ID_ACTIONS_ROLLDICE },
        { wxID_SEPARATOR },
        { XRCID("ID_ACT_TOFRONT"), ID_ACT_TOFRONT },
        { XRCID("ID_ACT_TOBACK"), ID_ACT_TOBACK },
        { wxID_SEPARATOR },
        { XRCID("ID_ACT_STACK"), ID_ACT_STACK },
        { XRCID("ID_ACT_TURNOVER"), ID_ACT_TURNOVER },
    };
    m_wndTBarMove = new CB::AuiToolBar(*this,
                                        moveArgs,
                                        IDR_TBAR_MOVE);
    // create the turnover popup menu
    OwnerPtr<wxMenu> menuTurnover = MakeOwner<wxMenu>();
    {
        static const CB::AuiToolBar::ToolArgs turnoverArgs[] = {
            { XRCID("ID_ACT_TURNOVER"), ID_ACT_TURNOVER },
            { XRCID("ID_ACT_TURNOVER_PREV"), ID_ACT_TURNOVER_PREV },
            { XRCID("ID_ACT_TURNOVER_RANDOM"), ID_ACT_TURNOVER_RANDOM },
        };
        std::unique_ptr<wxAuiToolBar, std::function<void(wxAuiToolBar*)>> toolbar(new CB::AuiToolBar(*this,
                                                                                                        turnoverArgs,
                                                                                                        IDR_TBMENU),
                                                                                    [](wxAuiToolBar* p)
                                                                                    {
                                                                                        p->Destroy();
                                                                                    }
        );
        for (const auto& arg : turnoverArgs)
        {
            CB::string str = CB::string::LoadString(arg.stringId);
            std::vector<wxString> tokens;
            wxStringTokenizer tokenizer(str, "\n");
            while (tokenizer.HasMoreTokens())
            {
                tokens.push_back(tokenizer.GetNextToken());
            }
            wxASSERT(!tokens.empty());
            wxASSERT(tokens.size() == size_t(2));
            wxMenuItem& menuItem = CheckedDeref(menuTurnover->Append(arg.xrcId, tokens.back(), tokens.front(), wxITEM_NORMAL));
            wxAuiToolBarItem& barItem = CheckedDeref(toolbar->FindTool(arg.xrcId));
            class SetWindow
            {
            public:
                SetWindow(wxAuiToolBarItem& i, wxWindow& w) :
                    item(i)
                {
                    item.SetWindow(&w);
                }
                ~SetWindow()
                {
                    item.SetWindow(nullptr);
                }
            private:
                wxAuiToolBarItem& item;
            } setWindow(barItem, *this);
            menuItem.SetBitmap(barItem.GetBitmap());
        }
    }
    m_wndTBarMove->SetDropdownMenu(XRCID("ID_ACT_TURNOVER"), std::move(menuTurnover));
    auiManager.AddPane(&*m_wndTBarMove, wxAuiPaneInfo().
                        Name("IDR_TBAR_MOVE"_cbstring).Caption(CB::string::LoadString(IDS_BARNAME_MOVE)).
                        ToolbarPane().Top().Layer(2));

    static const CB::AuiToolBar::ToolArgs playArgs[] = {
        { XRCID("ID_FILE_LOADMOVES"), ID_FILE_LOADMOVES },
        { XRCID("ID_PBCK_FINISH"), ID_PBCK_FINISH },
        { XRCID("ID_PBCK_DISCARD"), ID_PBCK_DISCARD },
        { wxID_SEPARATOR },
        { XRCID("ID_PBCK_START"), ID_PBCK_START },
        { XRCID("ID_PBCK_PREVIOUS"), ID_PBCK_PREVIOUS },
        { XRCID("ID_PBCK_NEXT"), ID_PBCK_NEXT, wxITEM_CHECK },
        { XRCID("ID_PBCK_END"), ID_PBCK_END },
        { wxID_SEPARATOR },
        { XRCID("ID_PBCK_NEXTHIST"), ID_PBCK_NEXTHIST },
        { XRCID("ID_PBCK_CLOSEHIST"), ID_PBCK_CLOSEHIST },
    };
    m_wndTBarPlay = new CB::AuiToolBar(*this,
                                        playArgs,
                                        IDR_TBAR_PLAYBACK);
    auiManager.AddPane(&*m_wndTBarPlay, wxAuiPaneInfo().
                        Name("IDR_TBAR_PLAYBACK"_cbstring).Caption(CB::string::LoadString(IDS_BARNAME_PLAYBACK)).
                        ToolbarPane().Top().Layer(2));

    wxCommandEvent dummy;
    OnViewStatusBar(dummy);

    if (!m_wndTrayPalA->Create(this, wxID_ANY))
    {
        CPP20_TRACE("Failed to create tray A palette dock window\n");
        AfxThrowMemoryException();      // fail to create
    }
    auiManager.AddPane(&*m_wndTrayPalA, wxAuiPaneInfo().
                        Name("CDockPaletteTrayA"_cbstring).Caption(CB::string::LoadString(IDS_TRAYA_TITLE)).
                        BestSize(200, 80).
                        Right().Position(1).Layer(1));

    if (!m_wndTrayPalB->Create(this, wxID_ANY))
    {
        CPP20_TRACE("Failed to create tray B palette dock window\n");
        AfxThrowMemoryException();      // fail to create
    }
    auiManager.AddPane(&*m_wndTrayPalB, wxAuiPaneInfo().
                        Name("CDockPaletteTrayB"_cbstring).Caption(CB::string::LoadString(IDS_TRAYB_TITLE)).
                        BestSize(200, 80).
                        Right().Position(2).Layer(1));

    if (!m_wndMarkPal->Create(this, wxID_ANY))
    {
        CPP20_TRACE("Failed to create marker palette dock window\n");
        AfxThrowMemoryException();      // fail to create
    }
    auiManager.AddPane(&*m_wndMarkPal, wxAuiPaneInfo().
                        Name("CDockPaletteMark"_cbstring).Caption(CB::string::LoadString(IDS_PAL_MARKERS)).
                        BestSize(200, 80).
                        Right().Position(3).Layer(1));

    if (!m_wndMessage->Create(*this))
    {
        CPP20_TRACE("Failed to create message window\n");
        AfxThrowMemoryException();      // fail to create
    }
    auiManager.AddPane(&*m_wndMessage, wxAuiPaneInfo().
                        Name("CReadMsgWnd"_cbstring).Caption(CB::string::LoadString(IDS_MESSAGE_WND)).
                        BestSize(200, 80).
                        Bottom().Layer(0));

    wxPersistentRegisterAndRestore(this);

    auiManager.Update();

    RestoreProfileSettings();
}

CMainFrame::~CMainFrame()
{
}

#if 0
// BUGFIX: Fix problem in MFC7.1 (VS2003)
LRESULT CMainFrame::OnDDEExecute(WPARAM wParam, LPARAM lParam)  //TODO: DLL20200618 REMOVE THIS!!
{
    ASSERT(!"needs testing");
    // unpack the DDE message
    UINT_PTR unused;
    HGLOBAL hData;
    VERIFY(UnpackDDElParam(WM_DDE_EXECUTE, lParam, &unused, (UINT_PTR*)&hData));

    // get the command string
    CB::string szCommand;
    try {
        class RAII
        {
        public:
            RAII(HGLOBAL h) :
                hData(h),
                lpsz(static_cast<CB::string::value_type*>(GlobalLock(hData)))
            {
            }
            const void* get() const { return lpsz; }
            ~RAII() { GlobalUnlock(hData); }
        private:
            const HGLOBAL hData;
            const void* const lpsz;
        } lpsz(hData);
        szCommand = static_cast<const CB::string::value_type*>(lpsz.get());
    }
    catch (...)
    {
    }

    // acknowledge now - before attempting to execute
    ::PostMessage((HWND)wParam, WM_DDE_ACK, (WPARAM)m_hWnd,
        ReuseDDElParam(lParam, WM_DDE_EXECUTE, WM_DDE_ACK,
        (UINT)0x8000, (UINT_PTR)hData));

    // don't execute the command when the window is disabled
    if (!IsWindowEnabled())
    {
        CPP20_TRACE(traceAppMsg, 0, "Warning: DDE command '{}' ignored because window is disabled.\n",
            szCommand);
        return 0;
    }

    // execute the command
    if (!AfxGetApp()->OnDDECommand(const_cast<CB::string::value_type*>(szCommand.v_str())))
        CPP20_TRACE(traceAppMsg, 0, "Error: failed to execute DDE command '{}'.\n", szCommand);

    return 0L;
}

int CMainFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CMDIFrameWndEx::OnCreate(lpCreateStruct) == -1)
        return -1;

    CMDITabInfo mdiTabParams;
    mdiTabParams.m_style = CMFCTabCtrl::STYLE_3D_VS2005; // other styles available...
    mdiTabParams.m_bActiveTabCloseButton = TRUE;      // set to FALSE to place close button at right of tab area
    mdiTabParams.m_bTabIcons = FALSE;    // set to TRUE to enable document icons on MDI taba
    mdiTabParams.m_bAutoColor = TRUE;    // set to FALSE to disable auto-coloring of MDI tabs
    mdiTabParams.m_bDocumentMenu = TRUE; // enable the document menu at the right edge of the tab area
    EnableMDITabbedGroups(TRUE, mdiTabParams);

    if (!m_wndMenuBar.Create(this))
    {
        TRACE0("Failed to create menubar\n");
        return -1;      // fail to create
    }
    m_wndMenuBar.SetPaneStyle(m_wndMenuBar.GetPaneStyle() | CBRS_SIZE_DYNAMIC | CBRS_TOOLTIPS | CBRS_FLYBY);

    // Prevent the menu bar from taking the focus on activation
    CMFCPopupMenu::SetForceMenuFocus(FALSE);

    // Build the main window tool bar.
    if (!m_wndToolBar.CreateEx(this, TBSTYLE_FLAT,
            CBRS_GRIPPER | WS_CHILD | WS_VISIBLE | CBRS_TOP |
            CBRS_TOOLTIPS | CBRS_FLYBY | CBRS_SIZE_DYNAMIC,
            CRect(0, 0, 0, 0), IDW_TOOLBAR_MAIN) ||
        !m_wndToolBar.LoadToolBar(IDR_GP_MAINFRAME))
    {
        TRACE("Failed to create toolbar\n");
        return -1;      // fail to create
    }

    if (!m_wndTBarView.CreateEx(this, TBSTYLE_FLAT,
            CBRS_GRIPPER | WS_CHILD | WS_VISIBLE | CBRS_TOP |
            CBRS_TOOLTIPS | CBRS_FLYBY | CBRS_SIZE_DYNAMIC,
            CRect(0, 0, 0, 0), IDW_TOOLBAR_VIEW) ||
        !m_wndTBarView.LoadToolBar(IDR_TBAR_VIEW))
    {
        TRACE("Failed to create toolbar\n");
        return -1;      // fail to create
    }

    if (!m_wndTBarMove.CreateEx(this, TBSTYLE_FLAT,
            CBRS_GRIPPER | WS_CHILD | WS_VISIBLE | CBRS_TOP |
            CBRS_TOOLTIPS | CBRS_FLYBY | CBRS_SIZE_DYNAMIC,
            CRect(0, 0, 0, 0), IDW_TOOLBAR_MOVE) ||
        !m_wndTBarMove.LoadToolBar(IDR_TBAR_MOVE))
    {
        TRACE("Failed to create toolbar\n");
        return -1;      // fail to create
    }

// TODO:  use CMFCDropDownToolbarButton or CMFCToolBarMenuButton?
#if 1
    // KLUDGE:  CMFCDropDownToolBar doesn't add images
    if (!CMFCToolBar::AddToolBarForImageCollection(IDR_TBMENU))
    {
        TRACE("Failed to load menu images\n");
        return -1;      // fail to create
    }

    if (!m_flipToolbar.Create(this,
                                CBRS_GRIPPER | WS_CHILD | CBRS_TOP |
                                CBRS_TOOLTIPS | CBRS_FLYBY | CBRS_SIZE_DYNAMIC,
                                IDR_TBMENU) ||
        !m_flipToolbar.LoadToolBar(IDR_TBMENU) ||
        !m_flipToolbar.GetSafeHwnd())
    {
        TRACE("Failed to create flip toolbar\n");
        return -1;      // fail to create
    }
    if (!m_wndTBarMove.ReplaceButton(ID_ACT_TURNOVER, CMFCDropDownToolbarButton(_T("Lorem Ipsum"), &m_flipToolbar)))
    {
        TRACE("Failed to replace flip button\n");
        return -1;      // fail to create
    }
#else
    if (!CMFCToolBar::AddToolBarForImageCollection(IDR_TBMENU))
    {
        TRACE("Failed to load menu images\n");
        return -1;      // fail to create
    }

    CMenu bar;
    bool rc = bar.LoadMenu(IDR_MENU_PLAYER_POPUPS);
    if (!rc)
    {
        TRACE("Failed to load popup menu\n");
        return -1;      // fail to create
    }
    CMenu& popup = CheckedDeref(bar.GetSubMenu(MENU_ACT_TURNOVER));
    if (!popup.m_hMenu)
    {
        TRACE("Failed to find flip menu\n");
        return -1;      // fail to create
    }
    if (!m_wndTBarMove.ReplaceButton(ID_ACT_TURNOVER, CMFCToolBarMenuButton(ID_ACT_TURNOVER, popup.m_hMenu, -1)))
    {
        TRACE("Failed to replace flip button\n");
        return -1;      // fail to create
    }
#endif

    if (!m_wndTBarPlay.CreateEx(this, TBSTYLE_FLAT,
            CBRS_GRIPPER | WS_CHILD | WS_VISIBLE | CBRS_TOP |
            CBRS_TOOLTIPS | CBRS_FLYBY | CBRS_SIZE_DYNAMIC,
            CRect(0, 0, 0, 0), IDW_TOOLBAR_PLAY) ||
        !m_wndTBarPlay.LoadToolBar(IDR_TBAR_PLAYBACK))
    {
        TRACE("Failed to create toolbar\n");
        return -1;      // fail to create
    }

    if (!m_wndStatusBar.Create(this) ||
        !m_wndStatusBar.SetIndicators(indicators, sizeof(indicators)/sizeof(UINT)))
    {
        TRACE0("Failed to create status bar\n");
        return -1;      // fail to create
    }
    m_wndStatusBar.SetPaneStyle(0, SBPS_STRETCH);

    CB::string str = CB::string::LoadString(IDS_TRAYA_TITLE);
    if (!m_wndTrayPalA->Create(str, this, CRect(0, 0, 200, 1000), TRUE, IDW_TRAY_PALETTEA,
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | CBRS_RIGHT | CBRS_FLOAT_MULTI))
    {
        TRACE0("Failed to create tray A palette dock window\n");
        return -1;      // fail to create
    }

    str = CB::string::LoadString(IDS_TRAYB_TITLE);
    if (!m_wndTrayPalB->Create(str, this, CRect(0, 0, 200, 1000), TRUE, IDW_TRAY_PALETTEB,
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | CBRS_RIGHT | CBRS_FLOAT_MULTI))
    {
        TRACE0("Failed to create tray B palette dock window\n");
        return -1;      // fail to create
    }

    str = CB::string::LoadString(IDS_PAL_MARKERS);
    if (!m_wndMarkPal->Create(str, this, CRect(0, 0, 200, 1000), TRUE, IDW_MARK_PALETTE,
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | CBRS_RIGHT | CBRS_FLOAT_MULTI))
    {
        TRACE0("Failed to create marker palette dock window\n");
        return -1;      // fail to create
    }

    str = CB::string::LoadString(IDS_MESSAGE_WND);
    if (!m_wndMessage->Create(str, this, CRect(0, 0, 300, 80), TRUE, IDW_MESSAGE_WINDOW,
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | CBRS_BOTTOM | CBRS_FLOAT_MULTI))
    {
        TRACE0("Failed to create message window\n");
        return -1;      // fail to create
    }

    CB::string strBarName = CB::string::LoadString(IDS_BARNAME_STANDARD);
    m_wndToolBar.SetWindowText(strBarName);

    strBarName = CB::string::LoadString(IDS_BARNAME_VIEW);
    m_wndTBarView.SetWindowText(strBarName);

    strBarName = CB::string::LoadString(IDS_BARNAME_MOVE);
    m_wndTBarMove.SetWindowText(strBarName);

    strBarName = CB::string::LoadString(IDS_BARNAME_PLAYBACK);
    m_wndTBarPlay.SetWindowText(strBarName);

    m_wndMenuBar.EnableDocking(CBRS_ALIGN_ANY);
    m_wndToolBar.EnableDocking(CBRS_ALIGN_ANY);
    m_wndTBarView.EnableDocking(CBRS_ALIGN_ANY);
    m_wndTBarMove.EnableDocking(CBRS_ALIGN_ANY);
    m_wndTBarPlay.EnableDocking(CBRS_ALIGN_ANY);
    m_wndTrayPalA->EnableDocking(CBRS_ALIGN_ANY);
    m_wndTrayPalB->EnableDocking(CBRS_ALIGN_ANY);
    m_wndMarkPal->EnableDocking(CBRS_ALIGN_ANY);
    m_wndMessage->EnableDocking(CBRS_ALIGN_ANY);
    EnableDocking(CBRS_ALIGN_ANY);

    DockPane(&m_wndMenuBar);

    // Setup topmost default tool bar layout.
    DockPane(&m_wndTBarPlay);
    DockPaneLeftOf(&m_wndTBarMove, &m_wndTBarPlay);
    DockPaneLeftOf(&m_wndTBarView, &m_wndTBarMove);
    DockPaneLeftOf(&m_wndToolBar, &m_wndTBarView);

    DockPane(&*m_wndTrayPalA, AFX_IDW_DOCKBAR_RIGHT);
    m_wndTrayPalB->DockToWindow(&*m_wndTrayPalA, CBRS_ALIGN_BOTTOM);
    m_wndMarkPal->DockToWindow(&*m_wndTrayPalB, CBRS_ALIGN_BOTTOM);

    DockPane(&*m_wndMessage, AFX_IDW_DOCKBAR_BOTTOM);

    //@@@@@ LoadBarState(szSectControlBars);
    //@@@@@ m_wndMDITabWindow.Install(this);

    return 0;
}

BOOL CMainFrame::LoadFrame(UINT nIDResource, DWORD dwDefaultStyle,
    CWnd *pParentWnd, CCreateContext *pContext)
{
    if (!CMDIFrameWndEx::LoadFrame(nIDResource, dwDefaultStyle, pParentWnd, pContext))
        return FALSE;
    return TRUE;
}
#endif

namespace {
    const CB::string szFramePath = "Persistent_Options/Window/frame/";
    const CB::string szConfigVer = "v1";
    const CB::string szEntryPerspective = "Perspective";
    const CB::string szEntryStatusBar = "StatusBar";
}

void CMainFrame::SaveProfileSettings()
{
    wxConfigBase& config = CheckedDeref(wxConfig::Get());
    wxConfigPathChanger setPath(&config, szFramePath);

    wxString perspective = szConfigVer + "\n" + auiManager.SavePerspective();
    CB_VERIFY(config.Write(szEntryPerspective, perspective));

    CB_VERIFY(config.Write(szEntryStatusBar, bool(m_wndStatusBar)));
}

void CMainFrame::RestoreProfileSettings()
{
    wxConfigBase& config = CheckedDeref(wxConfig::Get());
    wxConfigPathChanger setPath(&config, szFramePath);

    // status bar is initialized on, so only adjust to turn off
    if (!config.Read(szEntryStatusBar, true))
    {
        wxCommandEvent dummy;
        OnViewStatusBar(dummy);
    }

    wxString perspective = config.Read(szEntryPerspective, wxEmptyString);
    wxStringTokenizer tokenizer(perspective, "\n");
    if (tokenizer.HasMoreTokens() &&
        tokenizer.GetNextToken() == szConfigVer.wx_str() &&
        tokenizer.HasMoreTokens())
    {
        auiManager.LoadPerspective(tokenizer.GetNextToken());
    }
}

void CMainFrame::OnClose(wxCloseEvent& event)
{
    SaveProfileSettings();

    event.Skip();
}

/////////////////////////////////////////////////////////////////////////////

#if 0
BOOL CMainFrame::OnHelpInfo(HELPINFO* pHelpInfo)
{
    return TRUE;
}

void CMainFrame::WinHelp(DWORD_PTR dwData, UINT nCmd)
{
    if (dwData != 0)
        GetApp()->DoHelpContext(dwData);
    else
        GetApp()->DoHelpContents();
}

void CMainFrame::OnHelpIndex()
{
    GetApp()->DoHelpContents();
}
#endif

///////////////////////////////////////////////////////////////////////

void CMainFrame::OnIdle(wxIdleEvent& event)
{
    event.Skip();

    if (GetCurrentDocument() == NULL)
    {
       ShowPalettePanes(FALSE);
    }

    if (auiMgrScheduleUpdate)
    {
        auiMgrScheduleUpdate = false;
        auiManager.Update();
    }
}

#if 0
namespace {
    /* CB is currently a mix of MFC and wx,
        so need to send both kinds of msg */
    BOOL OnClosePalette(CWnd& pWnd)
    {
        pWnd.SendMessage(WM_PALETTE_HIDE);
        pWnd.SendMessageToDescendants(WM_PALETTE_HIDE, true, true);
        wxWindow* wxWnd = CB::FindWxWindow(pWnd);
        if (wxWnd)
        {
            wxCommandEvent event(WM_PALETTE_HIDE_WX);
            wxWnd->GetEventHandler()->ProcessEventLocally(event);
            CB::SendEventToDescendants(*wxWnd, event, true);
        }
        return true;
    }
}

BOOL CMainFrame::OnCloseMiniFrame(CPaneFrameWnd* pWnd)
{
    return OnClosePalette(CheckedDeref(pWnd));
}

BOOL CMainFrame::OnCloseDockingPane(CDockablePane* pWnd)
{
    return OnClosePalette(CheckedDeref(pWnd));
}
#endif

void CMainFrame::ShowPalettePanes(bool bShow)
{
    ShowPane(*m_wndTrayPalA, bShow);
    ShowPane(*m_wndTrayPalB, bShow);
    ShowPane(*m_wndMarkPal, bShow);
    ShowPane(*m_wndMessage, bShow);
}

void CMainFrame::ShowPane(wxWindow& wnd, bool show)
{
    wxAuiPaneInfo& pane = auiManager.GetPane(&wnd);
    wxASSERT(pane.IsOk());
    if (pane.IsShown() != show)
    {
        pane.Show(show);
        auiMgrScheduleUpdate = true;
    }
}

///////////////////////////////////////////////////////////////////////

void CMainFrame::UpdatePaletteWindow(wxWindow& pWnd, BOOL bIsOn)
{
#if 0
    if (pWnd.m_hWnd != NULL)       // Handle exists if palette allowed
    {
        BOOL bIsControlBar = pWnd.IsKindOf(RUNTIME_CLASS(CBasePane));
        BOOL bVisible = ((pWnd.GetStyle() & WS_VISIBLE) != 0);

        CMDIChildWndEx* pMDIChild = (CMDIChildWndEx*)MDIGetActive();
        if (pMDIChild == NULL || pMDIChild->IsIconic())
        {
            if (!bIsControlBar && bVisible)
                pWnd.ShowWindow(SW_HIDE);
            else if (bIsControlBar && bVisible)
                ShowPane(&dynamic_cast<CBasePane&>(pWnd), FALSE, FALSE, FALSE);
        }
        else
        {
            if (bIsOn && !bVisible)
            {
                if (!bIsControlBar)
                    pWnd.ShowWindow(SW_SHOW);
                else
                    ShowPane(&dynamic_cast<CBasePane&>(pWnd), TRUE, FALSE, FALSE);
            }
            else if (!bIsOn && bVisible)
            {
                if (!bIsControlBar)
                    pWnd.ShowWindow(SW_HIDE);
                else
                    ShowPane(&dynamic_cast<CBasePane&>(pWnd), FALSE, FALSE, FALSE);
            }
        }
    }
#else
    wxASSERT(pWnd.GetHandle());
    wxAuiPaneInfo& pane = auiManager.GetPane(&pWnd);
    wxASSERT(pane.IsOk());
    BOOL bVisible = pane.IsShown();
    wxAuiMDIChildFrame* pMDIChild = GetActiveChild();
    if (!pMDIChild)
    {
        if (bVisible)
        {
            pane.Show(false);
            auiMgrScheduleUpdate = true;
        }
    }
    else if (bIsOn != bVisible)
    {
        pane.Show(bIsOn);
        auiMgrScheduleUpdate = true;
    }
#endif
}

/////////////////////////////////////////////////////////////////////////////

wxDocument* CMainFrame::GetCurrentDocument()
{
    wxDocManager& docMgr = CheckedDeref(wxDocManager::GetDocumentManager());
    return docMgr.GetCurrentDocument();
}

CReadMsgWnd& CMainFrame::GetMessageWindow()
{
    return *m_wndMessage;
}

/////////////////////////////////////////////////////////////////////////////
// CMainFrame diagnostics

#if 0
#ifdef _DEBUG
void CMainFrame::AssertValid() const
{
    CMDIFrameWndEx::AssertValid();
}

void CMainFrame::Dump(CDumpContext& dc) const
{
    CMDIFrameWndEx::Dump(dc);
}

#endif //_DEBUG

/////////////////////////////////////////////////////////////////////////////
// CMainFrame message handlers

void CMainFrame::OnToggleMarkPalette()
{
    wxASSERT(!"dead code?");
    SendMessage(WM_COMMAND, ID_VIEW_MARKERPAL);
}

void CMainFrame::OnToggleTrayPaletteA()
{
    wxASSERT(!"dead code?");
    SendMessage(WM_COMMAND, ID_VIEW_TRAYA);
}

void CMainFrame::OnToggleTrayPaletteB()
{
    wxASSERT(!"dead code?");
    SendMessage(WM_COMMAND, ID_VIEW_TRAYB);
}

void CMainFrame::OnToggleMessagePalette()
{
    SendMessage(WM_COMMAND, ID_PBCK_READMESSAGE);
}

// Default handler for toolbar buttons. Disables and unchecks
// the button.
void CMainFrame::OnUpdateDisable(CCmdUI* pCmdUI)
{
    if (pCmdUI->m_pSubMenu != NULL)
    {
        // Need to handle menu that the submenu is connected to.
        pCmdUI->m_pMenu->EnableMenuItem(pCmdUI->m_nIndex,
            MF_BYPOSITION | MF_DISABLED | MF_GRAYED);
    }

    bool clearCheck = true;
    if (pCmdUI->m_pOther &&
        pCmdUI->m_pOther->IsKindOf(RUNTIME_CLASS(CMFCToolBar)))
    {
        CMFCToolBar* pToolBar = static_cast<CMFCToolBar*>(pCmdUI->m_pOther);
        clearCheck = bool(pToolBar->GetButtonStyle(pCmdUI->m_nIndex) & /*TBBS_CHECKBOX*/TBSTYLE_CHECK);
    }
    if (clearCheck)
    {
        pCmdUI->SetCheck(0);
    }

    pCmdUI->Enable(0);
}

// Handles deferred (via PostMessage) messages that need to be shown
// to the user. See GP.H for message details.
LRESULT CMainFrame::OnMessageBox(WPARAM wParam, LPARAM lParam)
{
    switch (wParam)
    {
        case WMB_MSGID:
            AfxMessageBox((UINT)lParam, MB_OK);
            break;
        case WMB_PTR_STATIC:
            AfxMessageBox(reinterpret_cast<const CB::string::value_type*>(lParam), MB_OK);
            break;
        case WMB_PTR_NEW:
            AfxMessageBox(reinterpret_cast<const CB::string::value_type*>(lParam), MB_OK);
            delete [] reinterpret_cast<const CB::string::value_type*>(lParam);
            break;
        case WMB_PTR_CBSTRING:
        {
            ASSERT(!"needs testing");
            auto p = reinterpret_cast<CB::string*>(lParam);
            AfxMessageBox(*p, MB_OK);
            delete p;
            break;
        }
        default:
            ASSERT(FALSE);      // SHOULD NEVER HAPPEN!
    }
    return (LRESULT)0;
}
#endif

void CMainFrame::OnUpdateEnable(wxUpdateUIEvent& pCmdUI)
{
    pCmdUI.Enable(true);
}

void CMainFrame::OnTile(wxCommandEvent& event)
{
    Tile(event.GetId() == XRCID("ID_WINDOW_TILE_HORZ") ? wxHORIZONTAL : wxVERTICAL);
}

void CMainFrame::OnUpdateTile(wxUpdateUIEvent& pCmdUI)
{
    pCmdUI.Enable(GetClientWindow()->GetPageCount() >= 2);
}

void CMainFrame::OnViewStatusBar(wxCommandEvent& event)
{
    if (!m_wndStatusBar)
    {
        m_wndStatusBar = &CreateStatusBar(indicators);
    }
    else
    {
        SetStatusBar(nullptr);
        delete &*m_wndStatusBar;
        m_wndStatusBar = nullptr;
    }
}

void CMainFrame::OnUpdateViewStatusBar(wxUpdateUIEvent& pCmdUI)
{
    pCmdUI.Enable(true);
    pCmdUI.Check(bool(m_wndStatusBar));
}

void CMainFrame::OnUpdateDisable(wxUpdateUIEvent& pCmdUI)
{
    if (pCmdUI.IsCheckable())
    {
        pCmdUI.Check(false);
    }
    pCmdUI.Enable(false);
}

void CMainFrame::OnPaneClose(wxAuiManagerEvent& event)
{
    wxAuiPaneInfo& pane = CheckedDeref(event.GetPane());
    int id = wxID_NONE;
    if (pane.window == &*m_wndMessage)
    {
        id = XRCID("ID_PBCK_READMESSAGE");
    }
    else if (pane.window == &*m_wndMarkPal)
    {
        id = XRCID("ID_VIEW_MARKERPAL");
    }
    else if (pane.window == &*m_wndTrayPalA)
    {
        id = XRCID("ID_VIEW_TRAYA");
    }
    else if (pane.window == &*m_wndTrayPalB)
    {
        id = XRCID("ID_VIEW_TRAYB");
    }
    else
    {
        wxASSERT(!"unexpected wnd");
    }
    if (id != wxID_NONE)
    {
        wxCommandEvent event2(wxEVT_MENU, id);
        ProcessWindowEvent(event2);
    }
    event.Skip();
}
