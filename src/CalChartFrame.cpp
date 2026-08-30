/*
 * CalChartFrame.cpp
 */

/*
   Copyright (C) 1995-2024  Garrick Brian Meeker, Richard Michael Powell

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include <cstring>
#include <fstream>
#include <ranges>
#include <sstream>

#include "CalChartFrame.h"

#include "AnimationErrorsPanel.h"
#include "AnimationPanel.h"
#include "BeatMapDialog.hpp"
#include "BugReportDialog.h"
#include "CalChartAnimation.h"
#include "CalChartAnimationErrors.h"
#include "CalChartApp.h"
#include "CalChartConfiguration.h"
#include "CalChartCoord.h"
#include "CalChartDebugExport.hpp"
#include "CalChartDrawing.h"
#include "CalChartPoint.h"
#include "CalChartPreferences.h"
#include "CalChartSheet.h"
#include "CalChartShow.h"
#include "CalChartShowMode.h"
#include "CalChartSplash.h"
#include "CalChartToolBar.h"
#include "CalChartView.h"
#include "ColorPalette.h"
#include "ContinuityBrowser.h"
#include "EditCurveAssignments.hpp"
#include "FieldCanvas.h"
#include "FieldControlsToolBar.h"
#include "FieldThumbnailBrowser.h"
#include "ModeSetupDialog.h"
#include "PerformanceDialog.hpp"
#include "PointPicker.h"
#include "PrintContinuityEditor.h"
#include "PrintPostScriptDialog.h"
#include "SetupInstruments.h"
#include "SetupMarchers.h"
#include "SystemConfiguration.h"
#include "TransitionSolverFrame.h"
#include "TransitionSolverView.h"
#include "ViewHandlers.hpp"
#include "ViewerPreviewDialog.h"
#include "ccvers.h"
#include "platconf.h"
#include "ui_enums.h"

#include <wx/help.h>
#include <wx/html/helpctrl.h>
#ifdef __WXMSW__
#include <wx/helpwin.h>
#endif
#include <wx/aui/auibar.h>
#include <wx/clipbrd.h>
#include <wx/cmdproc.h>
#include <wx/display.h>
#include <wx/filedlg.h>
#include <wx/tglbtn.h>

// v1: size_t (numPoints), void* (sheets)
// v2: size_t (numPoints), size_t (sizeof ImageRegistry), void* (image), void* (sheets)
static constexpr auto kSheetDataClipboardFormat = "CC_sheet_clipboard_v1";
static constexpr auto kSheetDataClipboardFormatV2 = "CC_sheet_clipboard_v2";

static const wxChar* file_wild = FILE_WILDCARDS;

static const auto kAUINames = std::array{
    "Field Thumbnails",
    "Controls ToolBar",
    "Continuities",
    "Marching Errors",
    "Animation",
    "Print Continuity",
    "Select and Move ToolBar",
    "Marcher ToolBar",
};

BEGIN_EVENT_TABLE(CalChartFrame, wxDocChildFrame)
EVT_CHAR(CalChartFrame::OnChar)
EVT_MENU(wxID_PAGE_SETUP, CalChartFrame::OnCmdPageSetup)
EVT_MENU(wxID_DELETE, CalChartFrame::OnCmdDelete)
EVT_MENU(wxID_ABOUT, CalChartFrame::OnCmdAbout)
EVT_MENU(wxID_HELP, CalChartFrame::OnCmdHelp)
EVT_TOOL(CALCHART__ViewZoomIn, CalChartFrame::OnCmd_ZoomIn)
EVT_TOOL(CALCHART__ViewZoomOut, CalChartFrame::OnCmd_ZoomOut)
EVT_MENU(CALCHART__prev_ss, CalChartFrame::OnCmd_prev_ss)
EVT_MENU(CALCHART__next_ss, CalChartFrame::OnCmd_next_ss)
EVT_MENU(CALCHART__file_bug, CalChartFrame::OnReportBug)
EVT_MENU(CALCHART__box, CalChartFrame::OnCmd_box)
EVT_MENU(CALCHART__poly, CalChartFrame::OnCmd_poly)
EVT_MENU(CALCHART__lasso, CalChartFrame::OnCmd_lasso)
EVT_MENU(CALCHART__curve, CalChartFrame::OnCmd_curve)
EVT_MENU(CALCHART__move, CalChartFrame::OnCmd_move)
EVT_MENU(CALCHART__swap, CalChartFrame::OnCmd_swap)
EVT_MENU(CALCHART__shape_line, CalChartFrame::OnCmd_shape_line)
EVT_MENU(CALCHART__shape_x, CalChartFrame::OnCmd_shape_x)
EVT_MENU(CALCHART__shape_cross, CalChartFrame::OnCmd_shape_cross)
EVT_MENU(CALCHART__shape_box, CalChartFrame::OnCmd_shape_box)
EVT_MENU(CALCHART__shape_ellipse, CalChartFrame::OnCmd_shape_ellipse)
EVT_MENU(CALCHART__shape_draw, CalChartFrame::OnCmd_shape_draw)
EVT_MENU(CALCHART__line, CalChartFrame::OnCmd_line)
EVT_MENU(CALCHART__rot, CalChartFrame::OnCmd_rot)
EVT_MENU(CALCHART__shear, CalChartFrame::OnCmd_shear)
EVT_MENU(CALCHART__reflect, CalChartFrame::OnCmd_reflect)
EVT_MENU(CALCHART__size, CalChartFrame::OnCmd_size)
EVT_MENU(CALCHART__genius, CalChartFrame::OnCmd_genius)
EVT_MENU(CALCHART__label_left, CalChartFrame::OnCmd_label_left)
EVT_MENU(CALCHART__label_right, CalChartFrame::OnCmd_label_right)
EVT_MENU(CALCHART__label_flip, CalChartFrame::OnCmd_label_flip)
EVT_MENU(CALCHART__label_hide, CalChartFrame::OnCmd_label_hide)
EVT_MENU(CALCHART__label_show, CalChartFrame::OnCmd_label_show)
EVT_MENU(CALCHART__label_visibility_toggle, CalChartFrame::OnCmd_label_visibility_toggle)
EVT_MENU(CALCHART__setsym0, CalChartFrame::OnCmd_setsym0)
EVT_MENU(CALCHART__setsym1, CalChartFrame::OnCmd_setsym1)
EVT_MENU(CALCHART__setsym2, CalChartFrame::OnCmd_setsym2)
EVT_MENU(CALCHART__setsym3, CalChartFrame::OnCmd_setsym3)
EVT_MENU(CALCHART__setsym4, CalChartFrame::OnCmd_setsym4)
EVT_MENU(CALCHART__setsym5, CalChartFrame::OnCmd_setsym5)
EVT_MENU(CALCHART__setsym6, CalChartFrame::OnCmd_setsym6)
EVT_MENU(CALCHART__setsym7, CalChartFrame::OnCmd_setsym7)
EVT_MENU(wxID_PREFERENCES, CalChartFrame::OnCmdPreferences)
EVT_SLIDER(CALCHART__slider_zoom, CalChartFrame::zoom_callback)
EVT_CHOICE(CALCHART__refnum_callback, CalChartFrame::OnCmd_ReferenceNumber)
EVT_CHOICE(CALCHART__GhostControls, CalChartFrame::OnCmd_GhostOption)
EVT_CHOICE(CALCHART__InstrumentChoice, CalChartFrame::OnCmd_InstrumentSelection)
EVT_CHOICE(CALCHART__SymbolChoice, CalChartFrame::OnCmd_SymbolSelection)
EVT_CHOICE(CALCHART__MarcherChoice, CalChartFrame::OnCmd_MarcherSelection)
EVT_TOOL(CALCHART__draw_paths, CalChartFrame::OnEnableDrawPaths)
EVT_BUTTON(CALCHART__ChangedColorPalette, CalChartFrame::OnCmd_ChangedColorPalette)
EVT_AUI_PANE_CLOSE(CalChartFrame::AUIIsClose)
END_EVENT_TABLE()

class CalChartPrintout : public wxPrintout {
public:
    CalChartPrintout(std::string const& title, CalChartDoc const& show, CalChart::Configuration const& config_)
        : wxPrintout(title)
        , mShow(show)
        , mConfig(config_)
    {
    }
    ~CalChartPrintout() override = default;
    bool HasPage(int pageNum) override { return static_cast<size_t>(pageNum) <= mShow.GetNumSheets(); }
    void GetPageInfo(int* minPage, int* maxPage, int* pageFrom, int* pageTo) override
    {
        *minPage = 1;
        *maxPage = static_cast<int>(mShow.GetNumSheets());
        *pageFrom = 1;
        *pageTo = static_cast<int>(mShow.GetNumSheets());
    }
    bool OnPrintPage(int pageNum) override
    {
        auto dc = wxPrintout::GetDC();
        auto sheet = mShow.CopySheet(static_cast<unsigned>(pageNum - 1));
        auto size = wxGetApp().GetGlobalPrintDialog().GetPrintData().GetOrientation();

        CalChartDraw::DrawForPrinting(dc, mConfig, mShow, sheet, 2 == size);
        return true;
    }
    CalChartDoc const& mShow;
    CalChart::Configuration const& mConfig;
};

// Main frame constructor
CalChartFrame::CalChartFrame(wxDocument* doc, wxView* view, CalChart::Configuration& config, wxDocParentFrame* frame,
    wxPoint const& pos, wxSize const& size)
    : wxDocChildFrame(doc, view, frame, -1, "CalChart", pos, size)
    , mConfig(config)
    , mAUIManager(new wxAuiManager(this))
    , mAdjustPaneIndex(kAUINames.size())
{
    // Give it an icon
    SetIcon(BandIcon());

    // Give it a status line
    CreateStatusBar(3);
    SetStatusText("Welcome to Calchart " CC_GIT_VERSION);

    wxUI::MenuProxy editMenu;
    wxUI::MenuBar{
        wxUI::Menu{
            "&File",
            wxUI::Item{ wxID_NEW, "&New Show\tCTRL-N", "Create a new show" },
            wxUI::Item{ wxID_OPEN, "&Open...\tCTRL-O", "Load a saved show" },
            wxUI::Item{ "&Import Continuity...\tCTRL-SHIFT-I", "Import continuity text", [this] { ImportContFile(); } },
            wxUI::Item{ wxID_SAVE, "&Save\tCTRL-S", "Save show" },
            wxUI::Item{ wxID_SAVEAS, "Save &As...\tCTRL-SHIFT-S", "Save show as a new name" },
            wxUI::Item{ "&Print...\tCTRL-P", "Print this show", [this] { OnPrint(); } },
            wxUI::Item{ "Preview...\tCTRL-SHIFT-P", "Preview this show", [this] { OnPrintPreview(); } },
            wxUI::Item{ wxID_PAGE_SETUP, "Page Setup...\tCTRL-SHIFT-ALT-P", "Setup Pages" },
            wxUI::Item{ "Print to PS...", "Print show to PostScript", [this] { OnLegacyPrint(); } },
            wxUI::Item{ "Export for Online Viewer...", "Export show to be viewed using the CalChart Online Viewer",
                [this] { OnExportViewerFile(); } },
            wxUI::Item{ "Export Viewer Beats...", "Export beats timing for the CalChart Online Viewer",
                [this] { OnExportViewerBeats(); } },
            wxUI::Item{ "Export to shw2...", "Export show to shw2 format", [this] { OnExportShw2File(); } },
            wxUI::Item{ wxID_PREFERENCES, "&Preferences\tCTRL-," },
            wxUI::Item{ wxID_CLOSE, "Close Window\tCTRL-W", "Close this window" },
            wxUI::Item{ wxID_EXIT, "&Quit\tCTRL-Q", "Quit CalChart" },
        },
        wxUI::Menu{
            "&Edit",
            wxUI::Item{ wxID_UNDO, "&Undo\tCTRL-Z" },
            wxUI::Item{ wxID_REDO, "&Redo\tCTRL-SHIFT-Z" },
            wxUI::Separator{},
            wxUI::Item{ "&Insert Sheet Before\tCTRL-[", "Insert a new stuntsheet before this one",
                [this] { OnInsertBefore(); } },
            wxUI::Item{
                "Insert Sheet &After\tCTRL-]", "Insert a new stuntsheet after this one", [this] { OnInsertAfter(); } },
            wxUI::Item{ wxID_DELETE, "&Delete Sheet\tCTRL-DEL", "Delete this stuntsheet" },
            wxUI::Item{ "&Copy Sheet\tCTRL-C", "Copy the current stuntsheet", [this] { OnCopySheet(); } },
            wxUI::Item{ "&Paste Sheet\tCTRL-V", "Paste the current stuntsheet", [this] { OnPasteSheet(); } },
            wxUI::Item{ "Insert Sheets From Other Show...", "Insert a saved stuntsheet after this one",
                [this] { OnInsertFromOtherShow(); } },
            wxUI::Item{ "&Relabel Sheets\tCTRL-R", "Relabel all stuntsheets after this one", [this] { OnRelabel(); } },
            wxUI::Item{ "Append Show...", "Append a show to the end", [this] { AppendShow(); } },
            wxUI::Separator{},
            wxUI::Item{ "Set &Up Marchers...\tCTRL-U", "Setup number of marchers", [this] { OnSetupMarchers(); } },
            wxUI::Item{ "Set &Instruments...\tCTRL-I", "Set instruments", [this] { OnSetupInstruments(); } },
            wxUI::Item{ "Set Show &Mode...", "Set the show mode", [this] { SetMode(); } },
            wxUI::Separator{},
            wxUI::Item{ "Marcher Picker...\tCTRL-SHIFT-A", "Marcher Picker", [this] { OnMarcherPicker(); } },
            wxUI::Item{ "Select &All...\tCTRL-A", "Select All Points", [this] { OnSelectAll(); } },
            wxUI::Separator{},
            wxUI::Item{ "Edit Curve Assignments...", "Edit Curve Assignments", [this] { OnEditCurveAssignments(); } },
            wxUI::Separator{},
            wxUI::Item{
                "Set Sheet &Title...\tCTRL-T", "Change the title of this stuntsheet", [this] { OnSetSheetTitle(); } },
            wxUI::Item{
                "Set &Beats...\tCTRL-B", "Change the number of beats for this stuntsheet", [this] { OnSetBeats(); } },
            wxUI::Item{ "Set Tempo...", "Change the tempo for this stuntsheet", [this] { OnSetTempo(); } },
            wxUI::Item{ "Edit Beat Map...", "Edit the beat map", [this] { OnEditBeatMap(); } },
            wxUI::Item{ "Set Media...", "Set the media for the show", [this] { OnSetMedia(); } },
            wxUI::Item{ "Clear Media...", "Clear the media for the show", [this] { OnClearMedia(); } },
            wxUI::Item{
                "Reset reference point...", "Reset the current reference point", [this] { OnResetReferencePoint(); } },
            wxUI::Separator{},
            wxUI::Item{ "Solve transition", "Solve the transition to the next sheet automatically",
                [this] { OnSolveTransition(); } },
        }
            .withProxy(editMenu),
        wxUI::Menu{
            "&View",
            wxUI::Item{ "Show Information", "Display show information", [this] { OnShowInformation(); } },
            wxUI::Item{ "View Animation\tCTRL-RETURN", "View Animation or Field", [this] { OnSwapAnimation(); } }
                .withProxy(mViewSwapFieldAndAnimate),
            wxUI::Separator{},
            wxUI::Item{ "Preview in Viewer (experimental)...", "Open the built-in CalChart Viewer preview",
                [this] { OnLaunchViewerPreview(); } },
            wxUI::Separator{},
            wxUI::MenuForEach{ CalChart::Ranges::enumerate_view(kAUINames),
                [this](auto&& whichAndName) {
                    auto&& [which, name] = whichAndName;
                    return wxUI::Item{
                        std::string("Show ") + name, std::string("Controls Displaying ") + name,
                        [this, which] { OnAdjustViews(which); }
                    }.withProxy(mAdjustPaneIndex.at(which));
                } },
            wxUI::Separator{},
            wxUI::CheckItem{ "Draw Paths", "Draw Paths",
                [this](wxCommandEvent& event) { GetFieldView()->OnEnableDrawPaths(event.IsChecked()); } }
                .withProxy(mDrawPaths),
            wxUI::Separator{},
            wxUI::Item{ "Disable Ghost View", "Turn off ghost view", [this] { OnGhostOption(GhostSource::disabled); } }
                .withProxy(mGhostOff),
            wxUI::Item{ "Ghost Next Sheet", "Draw a ghost of the next stuntsheet",
                [this] { OnGhostOption(GhostSource::next); } },
            wxUI::Item{ "Ghost Previous Sheet", "Draw a ghost of the previous stuntsheet",
                [this] { OnGhostOption(GhostSource::previous); } },
            wxUI::Item{ "Ghost Particular Sheet...", "Draw a ghost of a particular stuntsheet",
                [this] { OnGhostOption(GhostSource::specific); } },
            wxUI::Separator{},
            wxUI::Item{ "Zoom to Fit\tCTRL-0", "Zoom to fit", [this] { OnZoomFit(); } },
            wxUI::Item{ "Zoom In\tCTRL-+", "Zoom In", [this] { OnZoomIn(); } },
            wxUI::Item{ "Zoom In\tCTRL--", "Zoom Out", [this] { OnZoomOut(); } },
        },
        wxUI::Menu{
            "&Field Image",
            wxUI::CheckItem{
                "Show Background Images", "Toggle showing background images", [this] { OnShowBackgroundImages(); } }
                .withProxy(mShowBackgroundImages),
            wxUI::Item{ "Add Background Image...", "Add a background image", [this] { OnAddBackgroundImage(); } },
            wxUI::CheckItem{
                "Image Adjust Mode...", "Mode to adjust background images", [this] { OnAdjustBackgroundImageMode(); } }
                .withProxy(mAdjustBackgroundImageMode),
        },
        wxUI::Menu{
            "&Debug",
            wxUI::Item{
                "Show Draw Performance...", "Display draw performance metrics", [this] { OnShowDrawPerformance(); } },
            wxUI::Item{ "Export Debug Dump...", "Export debug information for troubleshooting",
                [this] { OnExportDebugDump(); } },
        },
        wxUI::Menu{
            "&Help",
            wxUI::Item{ wxID_ABOUT, "&About CalChart...", "Information about the program" },
            wxUI::Item{ wxID_HELP, "&Help on CalChart...\tCTRL-H", "Help on using CalChart" },
            wxUI::Item{ "Report a &Bug...\tCTRL-SHIFT-B", "Report a bug to GitHub",
                [this](wxCommandEvent& e) { OnReportBug(e); } },
        }
    }.fitTo(this);
    // A nice touch: a history of files visited. Use this menu.
    // causes a crash :(
    // view->GetDocumentManager()->FileHistoryUseMenu(file_menu);

    // Add a toolbar
    mSelectAndMoveToolBar = CreateSelectAndMoves(this, wxID_ANY, wxAUI_TB_DEFAULT_STYLE | wxAUI_TB_OVERFLOW);
    mSelectAndMoveToolBar->SetFont(ResizeFont(mSelectAndMoveToolBar->GetFont(), GetToolBarFontSize()));
    mMarcherToolBar = CreateDotModifiers(this, wxID_ANY, wxAUI_TB_DEFAULT_STYLE | wxAUI_TB_OVERFLOW);
    mMarcherToolBar->SetFont(ResizeFont(mMarcherToolBar->GetFont(), GetToolBarFontSize()));

    // sanity: Don't let the user zoom too low
    {
        auto zoom_size = mConfig.Get_FieldFrameZoom_3_6_0();
        if (zoom_size < 0.01) {
            mConfig.Set_FieldFrameZoom_3_6_0(0.01);
        }
    }

    mCanvas = new FieldCanvas(this, static_cast<CalChartView*>(view), mConfig.Get_FieldFrameZoom_3_6_0(), mConfig);
    // set scroll rate 1 to 1, so we can have even scrolling of whole field
    mCanvas->SetScrollRate(1, 1);

    // Create all the other things attached to the frame:
    mControls = FieldControls::CreateToolBar(
        this, wxID_ANY, wxAUI_TB_DEFAULT_STYLE | wxAUI_TB_OVERFLOW | wxAUI_TB_TEXT, mConfig);
    FieldControls::SetZoomAmount(this, mConfig.Get_FieldFrameZoom_3_6_0());

    mContinuityBrowser = new ContinuityBrowser(this, GetContinuityBrowserConstructSize(), mConfig);
    mFieldThumbnailBrowser = new FieldThumbnailBrowser(
        mConfig, this, wxID_ANY, wxDefaultPosition, GetFieldThumbnailBrowserConstructSize());
    mAnimationErrorsPanel = new AnimationErrorsPanel(this);
    mAnimationPanel = new AnimationPanel(mConfig, this, true);
    mPrintContinuityEditor = new PrintContinuityEditor(this, mConfig);

    // for doing mini and main panels
    mShadowAnimationPanel = new AnimationPanel(mConfig, this, false);

    // update our lookups:
    mLookupSubWindows = {
        mFieldThumbnailBrowser,
        mControls,
        mContinuityBrowser,
        mAnimationErrorsPanel,
        mAnimationPanel,
        mPrintContinuityEditor,
        mSelectAndMoveToolBar,
        mMarcherToolBar,
    };

    for (auto&& [which, window] : CalChart::Ranges::enumerate_view(mLookupSubWindows)) {
        mLookupSubWindowToIndex[window] = which;
    }

    // now patch up the controls with the views:
    SetViewsOnComponents(GetFieldView());

    // Now determine what to show and not show.
    mAUIManager->AddPane(mCanvas, wxAuiPaneInfo().Name("Field").CenterPane().Show());
    mAUIManager->AddPane(mShadowAnimationPanel, wxAuiPaneInfo().Name("ShadowAnimation").CenterPane().Hide());

    // And layout the default way things should look
    mAUIManager->AddPane(mFieldThumbnailBrowser,
        wxAuiPaneInfo().Name(kAUINames[0]).Caption(kAUINames[0]).Left().BestSize(GetFieldThumbnailBrowserSize()));
    mAUIManager->AddPane(
        mAnimationPanel, wxAuiPaneInfo().Name(kAUINames[4]).Caption(kAUINames[4]).Left().BestSize(GetAnimationSize()));
    mAUIManager->AddPane(mContinuityBrowser,
        wxAuiPaneInfo().Name(kAUINames[2]).Caption(kAUINames[2]).Right().BestSize(GetContinuityBrowserSize()));
    mAUIManager->AddPane(mAnimationErrorsPanel,
        wxAuiPaneInfo().Name(kAUINames[3]).Caption(kAUINames[3]).Right().BestSize(GetAnimationErrorsSize()));
    mAUIManager->AddPane(mPrintContinuityEditor,
        wxAuiPaneInfo().Name(kAUINames[5]).Caption(kAUINames[5]).Right().BestSize(GetPrintContinuitySize()));
    mAUIManager->AddPane(mControls, wxAuiPaneInfo().Name(kAUINames[1]).Caption(kAUINames[1]).ToolbarPane().Top());
    mAUIManager->AddPane(
        mSelectAndMoveToolBar, wxAuiPaneInfo().Name(kAUINames[6]).Caption(kAUINames[6]).ToolbarPane().Left());
    mAUIManager->AddPane(mMarcherToolBar, wxAuiPaneInfo().Name(kAUINames[7]).Caption(kAUINames[7]).ToolbarPane().Top());

    mAUIManager->Update();

    // restore the manager with the Current visability
    if (auto lastLayout = mConfig.Get_CalChartFrameAUILayout_3_6_1(); lastLayout != "") {
        mAUIManager->LoadPerspective(lastLayout, true);
    }

    // adjust the menu items to reflect.
    for (auto i : std::views::iota(0ul, kAUINames.size())) {
        ChangePaneVisibility(mAUIManager->GetPane(mLookupSubWindows.at(i)).IsShown(), i);
    }

    ChangeMainFieldVisibility(mMainFieldVisible);

    SetTitle(static_cast<CalChartDoc*>(doc)->GetTitle());

    // Update the command processor with the undo/redo menu items
    editMenu->FindItem(wxID_UNDO)->Enable(false);
    editMenu->FindItem(wxID_REDO)->Enable(false);
    doc->GetCommandProcessor()->SetEditMenu(editMenu.control());
    doc->GetCommandProcessor()->Initialize();

    // Update the tool bar
    SetCurrentSelect(mCanvas->GetCurrentSelect());
    SetCurrentMove(mCanvas->GetCurrentMove());
    refreshGhostOptionStates();

    // Show the frame
    OnUpdate();
    mCanvas->wxWindow::SetFocus();
    // make sure we restore the scroll to the last place we were.
    mCanvas->Scroll(mConfig.Get_FieldCanvasScrollX(), mConfig.Get_FieldCanvasScrollY());

    mCanvas->Refresh();

    // re-set the size
    SetSize(size);
    Show(true);
}

CalChartFrame::~CalChartFrame()
{
    // Clean up modeless dialogs
    if (mPerformanceDialog) {
        mPerformanceDialog->Destroy();
        mPerformanceDialog = nullptr;
    }

    mAUIManager->UnInit();
}

// View has closed us, clean things up for next time.
void CalChartFrame::OnClose()
{
    mConfig.Set_FieldFramePositionX(GetPosition().x);
    mConfig.Set_FieldFramePositionY(GetPosition().y);
    mConfig.Set_FieldFrameWidth(GetSize().x);
    mConfig.Set_FieldFrameHeight(GetSize().y);
    mConfig.Set_FieldCanvasScrollX(mCanvas->GetViewStart().x);
    mConfig.Set_FieldCanvasScrollY(mCanvas->GetViewStart().y);

    // just to make sure we never end up hiding the Field
    ShowFieldAndHideAnimation(true);
    mConfig.Set_CalChartFrameAUILayout_3_6_1(mAUIManager->SavePerspective().utf8_string());
    SetViewsOnComponents(nullptr);
}

// the default wxView print doesn't handle landscape.  rolling our own
void CalChartFrame::OnPrint()
{
    // grab our current page setup.
    wxPrinter printer(&(wxGetApp().GetGlobalPrintDialog()));
    CalChartPrintout printout("My Printout", *GetShow(), mConfig);
    wxPrintDialogData& printDialog = printer.GetPrintDialogData();

    int minPage, maxPage, pageFrom, pageTo;
    printout.GetPageInfo(&minPage, &maxPage, &pageFrom, &pageTo);
    printDialog.SetMinPage(minPage);
    printDialog.SetMaxPage(maxPage);

    if (!printer.Print(this, &printout, true)) {
        if (wxPrinter::GetLastError() == wxPRINTER_ERROR) {
            wxMessageBox("A problem was encountered when trying to print", "Printing", wxOK);
        }
    } else {
        wxGetApp().GetGlobalPrintDialog() = printer.GetPrintDialogData();
    }
}

// the default wxView print doesn't handle landscape.  rolling our own
void CalChartFrame::OnPrintPreview()
{
    // grab our current page setup.
    auto preview = new wxPrintPreview(new CalChartPrintout("My Printout", *GetShow(), mConfig),
        new CalChartPrintout("My Printout", *GetShow(), mConfig), &wxGetApp().GetGlobalPrintDialog());
    if (!preview->Ok()) {
        delete preview;
        wxMessageBox(
            "There was a problem previewing.\nPerhaps your current printer is not set correctly?", "Previewing", wxOK);
        return;
    }
    auto frame = new wxPreviewFrame(preview, this, "Show Print Preview");
    frame->Centre(wxBOTH);
    frame->Initialize();
    frame->Show(true);
}

void CalChartFrame::OnCmdPageSetup(wxCommandEvent&)
{
    wxPageSetupData mPageSetupData;
    mPageSetupData.EnableOrientation(true);

    wxPageSetupDialog pageSetupDialog(this, &mPageSetupData);
    if (pageSetupDialog.ShowModal() == wxID_OK)
        mPageSetupData = pageSetupDialog.GetPageSetupData();
    // pass the print data to our global print dialog
    wxGetApp().GetGlobalPrintDialog().SetPrintData(mPageSetupData.GetPrintData());
}

void CalChartFrame::OnLegacyPrint()
{
    if (GetShow()) {
        auto localConfig = mConfig.Copy();
        PrintPostScriptDialog dialog(static_cast<CalChartDoc*>(GetDocument()), localConfig, this);
        if (dialog.ShowModal() == wxID_OK) {
            wxCalChart::AssignConfig(localConfig);
            dialog.PrintShow();
        }
    }
}

void CalChartFrame::OnExportViewerFile()
{
    if (GetShow() == nullptr) {
        return;
    }
    wxFileDialog saveFileDialog(
        this, _("Save viewer file"), "", "", "viewer files (*.viewer)|*.viewer", wxFD_SAVE | wxFD_OVERWRITE_PROMPT);

    if (saveFileDialog.ShowModal() == wxID_CANCEL) {
        return;
    }

    GetShow()->exportViewerFile(std::filesystem::path{ saveFileDialog.GetPath().utf8_string() });
}

void CalChartFrame::OnExportViewerBeats()
{
    if (GetShow() == nullptr) {
        return;
    }

    auto showTitle = GetShow()->GetTitle().utf8_string();
    if (showTitle.empty()) {
        showTitle = "untitled";
    }

    wxFileDialog saveFileDialog(this, _("Save viewer beats file"), "", showTitle + ".beats.json",
        "beats files (*.beats.json)|*.beats.json", wxFD_SAVE | wxFD_OVERWRITE_PROMPT);

    if (saveFileDialog.ShowModal() == wxID_CANCEL) {
        return;
    }

    GetShow()->exportViewerBeatsFile(std::filesystem::path{ saveFileDialog.GetPath().utf8_string() });
}

void CalChartFrame::OnExportShw2File()
{
    if (GetShow() == nullptr) {
        return;
    }

    auto showTitle = GetShow()->GetTitle().ToStdString();
    if (showTitle.empty()) {
        showTitle = "untitled";
    }

    wxFileDialog saveFileDialog(this, _("Save shw2 file"), "", showTitle + ".shw2", "shw2 files (*.shw2)|*.shw2",
        wxFD_SAVE | wxFD_OVERWRITE_PROMPT);

    if (saveFileDialog.ShowModal() == wxID_CANCEL) {
        return;
    }

    auto o = std::ofstream(std::filesystem::path{ saveFileDialog.GetPath().ToStdString() });

    o << std::setw(0) << GetShow()->toJSON() << std::endl;
}

void CalChartFrame::OnCmdPreferences(wxCommandEvent&)
{
    auto localConfig = mConfig.Copy();
    CalChartPreferences dialog1(this, localConfig);
    if (dialog1.ShowModal() == wxID_OK) {
        // here's where we flush out the configuration.
        wxCalChart::AssignConfig(localConfig);
        GetFieldView()->OnUpdate(nullptr);
    }
}

void CalChartFrame::OnInsertBefore()
{
    GetFieldView()->DoInsertSheets({ GetShow()->CopyCurrentSheet() }, GetFieldView()->GetCurrentSheetNum());
    GetFieldView()->GoToPrevSheet();
}

void CalChartFrame::OnInsertAfter()
{
    GetFieldView()->DoInsertSheets({ GetShow()->CopyCurrentSheet() }, GetFieldView()->GetCurrentSheetNum() + 1);
    GetFieldView()->GoToNextSheet();
}

void CalChartFrame::OnInsertFromOtherShow()
{
    auto s = wxFileSelector("Add Sheets from Other Shows", wxEmptyString, wxEmptyString, wxEmptyString, file_wild);
    if (s.IsEmpty()) {
        return;
    }
    CalChartDoc show;
    if (!(&show)->OnOpenDocument(s)) {
        (void)wxMessageBox("Error Opening show", "Load Error");
        return;
    }
    if ((&show)->GetNumPoints() != GetShow()->GetNumPoints()) {
        (void)wxMessageBox("The blocksize doesn't match", "Import Error");
        return;
    }
    constexpr auto prompt = "Enter the {} sheet number (highest possible: {})";
    auto begin
        = wxGetTextFromUser(std::format(prompt, "beginning", show.GetNumSheets()), "First Sheet Number", "1", this);
    auto beginValue = 0UL;
    if (!begin || !begin.ToULong(&beginValue) || beginValue < 1 || beginValue > show.GetNumSheets()) {
        (void)wxMessageBox("Not a valid sheet number", "Insert Failed");
        return;
    }
    auto endValue = 0UL;
    if (beginValue != (&show)->GetNumSheets()) {
        auto end = wxGetTextFromUser(
            std::format(prompt, "ending", (&show)->GetNumSheets()), "Last Sheet Number", begin, this);
        if (!end || !end.ToULong(&endValue) || endValue < beginValue || endValue > show.GetNumSheets()) {
            (void)wxMessageBox("Not a valid sheet number", "Insert Failed");
            return;
        }
    } else {
        // don't ask user if the first sheet they want to copy over is the last
        // sheet in the show being copied from
        endValue = beginValue;
    }

    auto sheets
        = (&show)->CopySheets() | std::views::drop(beginValue - 1) | std::views::take(endValue - beginValue + 1);
    GetFieldView()->DoInsertSheets(
        CalChart::Show::Sheet_container_t(sheets.begin(), sheets.end()), GetFieldView()->GetCurrentSheetNum() + 1);
}

namespace {
auto toClipboardDataV2(CalChartDoc const& show) -> std::vector<std::byte>
{
    CalChart::ImageRegistry registry;
    auto serializedSheet = show.GetSheetSerializedOnCurrentSheet(registry);

    auto serializedRegistry = CalChart::Serialize(registry);

    auto numPoints = show.GetNumPoints();
    auto bytesForNumPoints = sizeof(numPoints);

    auto imageRegistrySize = serializedRegistry.size();
    auto bytesForImageRegistrySize = sizeof(imageRegistrySize);

    auto bytesForSheetData = serializedSheet.size();
    auto totalBytes = bytesForNumPoints + bytesForImageRegistrySize + imageRegistrySize + bytesForSheetData;

    std::vector<std::byte> clipboardData(totalBytes);
    auto* ptr = clipboardData.data();
    memcpy(ptr, &numPoints, bytesForNumPoints);
    ptr += bytesForNumPoints;
    memcpy(ptr, &imageRegistrySize, bytesForImageRegistrySize);
    ptr += bytesForImageRegistrySize;
    memcpy(ptr, serializedRegistry.data(), serializedRegistry.size());
    ptr += serializedRegistry.size();
    memcpy(ptr, serializedSheet.data(), bytesForSheetData);
    return clipboardData;
}

auto fromClipboardData(size_t numPoints, CalChart::Reader reader, CalChart::ImageRegistry registry)
    -> CalChart::Show::Sheet_container_t
{
    reader.Get<uint32_t>();
    reader.Get<uint32_t>();

    return CalChart::Show::Sheet_container_t(1, CalChart::Sheet(numPoints, reader, registry));
}

auto fromClipboardDataV1(CalChartDoc const& show, std::span<std::byte const> data) -> CalChart::Show::Sheet_container_t
{
    auto numPoints = show.GetNumPoints();
    auto dataNumPoints = numPoints;
    auto const* ptr = data.data();
    memcpy(&dataNumPoints, ptr, sizeof(numPoints));
    if (numPoints != dataNumPoints) {
        throw std::runtime_error(
            std::format("Cannot paste - number of points in pasted sheet ({}) does not match number "
                        "of points in current show ({})",
                dataNumPoints, numPoints));
    }
    return fromClipboardData(numPoints, CalChart::Reader{ data.subspan(sizeof(numPoints)) }, {});
}

auto fromClipboardDataV2(CalChartDoc const& show, std::span<std::byte const> data) -> CalChart::Show::Sheet_container_t
{
    auto numPoints = show.GetNumPoints();
    auto dataNumPoints = numPoints;
    auto const* ptr = data.data();
    memcpy(&dataNumPoints, ptr, sizeof(numPoints));
    if (numPoints != dataNumPoints) {
        throw std::runtime_error(
            std::format("Cannot paste - number of points in pasted sheet ({}) does not match number "
                        "of points in current show ({})",
                dataNumPoints, numPoints));
    }
    ptr += sizeof(numPoints);
    data = data.subspan(sizeof(numPoints));
    size_t imageRegistrySize = 0;
    memcpy(&imageRegistrySize, ptr, sizeof(imageRegistrySize));
    data = data.subspan(sizeof(imageRegistrySize));

    auto [registry, reader] = CalChart::CreateImageRegistry(CalChart::Reader{ data });
    return fromClipboardData(numPoints, reader, registry);
}
}

void CalChartFrame::OnCopySheet()
{
    if (wxTheClipboard->Open()) {
        std::unique_ptr<wxCustomDataObject> clipboardObject(
            new wxCustomDataObject(wxString{ kSheetDataClipboardFormatV2 }));

        auto clipboardData = toClipboardDataV2(*GetShow());
        clipboardObject->SetData(clipboardData.size(), clipboardData.data());

        wxTheClipboard->SetData(clipboardObject.release());
        wxTheClipboard->Close();
    }
}

void CalChartFrame::OnPasteSheet()
{
    if (wxTheClipboard->Open()) {
        if (wxTheClipboard->IsSupported(wxString{ kSheetDataClipboardFormat })) {
            wxCustomDataObject clipboardObject(wxString{ kSheetDataClipboardFormat });
            wxTheClipboard->GetData(clipboardObject);
            try {
                auto sht = fromClipboardDataV1(*GetShow(),
                    { static_cast<std::byte const*>(clipboardObject.GetData()), clipboardObject.GetDataSize() });
                GetFieldView()->DoInsertSheets(sht, GetFieldView()->GetCurrentSheetNum());
            } catch (std::exception const& e) {

                wxMessageBox(e.what());
                wxTheClipboard->Close();
                return;
            }
        }
        if (wxTheClipboard->IsSupported(wxString{ kSheetDataClipboardFormatV2 })) {
            wxCustomDataObject clipboardObject(wxString{ kSheetDataClipboardFormat });
            wxTheClipboard->GetData(clipboardObject);
            try {
                auto sht = fromClipboardDataV2(*GetShow(),
                    { static_cast<std::byte const*>(clipboardObject.GetData()), clipboardObject.GetDataSize() });
                GetFieldView()->DoInsertSheets(sht, GetFieldView()->GetCurrentSheetNum());
            } catch (std::exception const& e) {

                wxMessageBox(e.what());
                wxTheClipboard->Close();
                return;
            }
        }
        wxTheClipboard->Close();
    }
}

void CalChartFrame::OnCmdDelete(wxCommandEvent&)
{
    if (GetFieldView()->GetNumSheets() > 1) {
        GetFieldView()->DoDeleteSheet(GetFieldView()->GetCurrentSheetNum());
    }
}

// grey out if we're on a sheet
void CalChartFrame::OnRelabel()
{
    if (GetFieldView()->GetCurrentSheetNum() + 1 >= GetFieldView()->GetNumSheets()) {
        (void)wxMessageBox("This can't used on the last stuntsheet", "Relabel sheets");
        return;
    }
    auto failMessage = GetFieldView()->DoRelabel();
    if (failMessage.has_value()) {
        (void)wxMessageBox(*failMessage, "Relabel sheets");
    }
}

void CalChartFrame::OnSetSheetTitle()
{
    if (GetShow()) {
        if (auto s = wxGetTextFromUser("Enter the sheet title", GetShow()->GetSheetNameOnCurrentSheet(),
                GetShow()->GetSheetNameOnCurrentSheet(), this)
                .utf8_string();
            !s.empty()) {
            GetFieldView()->DoSetSheetTitle(s);
        }
    }
}

void CalChartFrame::OnSetBeats()
{
    if (GetShow()) {
        std::string buf = std::format("{}", GetShow()->GetSheetBeatsOnCurrentSheet());
        if (auto s = wxGetTextFromUser("Enter the number of beats", GetShow()->GetSheetNameOnCurrentSheet(), buf, this);
            !s.empty()) {
            long val{};
            if (s.ToLong(&val)) {
                GetFieldView()->DoSetSheetBeats(static_cast<int>(val));
            }
        }
    }
}

void CalChartFrame::OnSetTempo()
{
    if (GetShow()) {
        std::string buf = std::format("{}", GetShow()->GetSheetTempoOnCurrentSheet());
        if (auto s = wxGetTextFromUser("Enter the tempo", GetShow()->GetSheetNameOnCurrentSheet(), buf, this);
            !s.empty()) {
            long val{};
            if (s.ToLong(&val) && val > 0) {
                GetFieldView()->DoSetSheetTempo(static_cast<int>(val));
            } else {
                wxMessageBox("Tempo must be a number greater than 0.", "Invalid Tempo", wxOK | wxICON_ERROR, this);
            }
        }
    }
}

void CalChartFrame::OnEditBeatMap()
{
    if (GetShow()) {
        auto sheetBeatInfo = GetShow()->GetSheetsBeatInfo();
        auto beats = GetShow()->GetSheetsBeats();
        auto beatInfos = CalChart::Ranges::ToVector<BeatSheetInfo>(CalChart::Ranges::zip_view(sheetBeatInfo, beats));
        BeatMapDialog dialog(beatInfos, this);
        if (dialog.ShowModal() == wxID_OK) {
            GetFieldView()->DoSetSheetsBeatInfoCommand(
                CalChart::Ranges::ToVector<CalChart::SheetBeatInfo>(dialog.GetBeatSheetInfo()
                    | std::views::transform([](auto&& beatInfoAndTempo) { return std::get<0>(beatInfoAndTempo); })));
        }
    }
}

void CalChartFrame::OnSetMedia()
{
    wxFileDialog openFileDialog(this, "Open Music File", "", "",
        "Audio files (*.mp3;*.m4a;*.wav;*.aac)|*.mp3;*.m4a;*.wav;*.aac|All files (*.*)|*.*",
        wxFD_OPEN | wxFD_FILE_MUST_EXIST);

    if (openFileDialog.ShowModal() == wxID_CANCEL) {
        return;
    }

    if (auto media = CalChart::ToFileData(std::filesystem::path{ openFileDialog.GetPath().utf8_string() }); media) {
        GetFieldView()->DoSetMediaCommand(std::move(*media));
    } else {
        wxMessageBox("Failed to read media file.", "Error", wxOK | wxICON_ERROR, this);
    }
}

void CalChartFrame::OnClearMedia() { GetFieldView()->DoSetMediaCommand({}); }

void CalChartFrame::OnSetupMarchers()
{
    if (GetShow()) {
        SetupMarchers dialog(*GetShow(), this);
        if (dialog.ShowModal() == wxID_OK) {
            GetFieldView()->DoSetupMarchers(dialog.GetLabelsAndInstruments(), dialog.GetNumberColumns());
        }
    }
}

void CalChartFrame::OnSetupInstruments()
{
    if (GetShow()) {
        SetupInstruments dialog(*GetShow(), this);
        if (dialog.ShowModal() == wxID_OK) {
            GetFieldView()->DoSetInstruments(dialog.GetInstruments());
        }
    }
}

void CalChartFrame::OnMarcherPicker()
{
    if (!GetShow()) {
        return;
    }
    if (auto selections = PromptUserToPickMarchers(this, *GetShow()); selections.has_value()) {
        GetShow()->SetSelectionList(GetShow()->MakeSelectByLabels(*selections));
    }
}

void CalChartFrame::OnSelectAll()
{
    if (GetShow()) {
        GetShow()->SetSelectionList(GetShow()->MakeSelectAll());
    }
}

void CalChartFrame::OnEditCurveAssignments()
{
    auto* show = GetShow();
    if (!show) {
        return;
    }
    if (auto curveAssignment = PromptUserForCurveAssignment(this, *show); curveAssignment) {
        GetFieldView()->DoAssignPointsToCurve(
            curveAssignment->first, GetShow()->GetPointsFromLabels(curveAssignment->second));
    }
}

void CalChartFrame::ShowFieldAndHideAnimation(bool showField)
{
    // when we are going to show field, pause the animation
    if (showField) {
        mShadowAnimationPanel->SetPlayState(false);
    }
    mAUIManager->GetPane("Field").Show(showField);
    mAUIManager->GetPane("ShadowAnimation").Show(!showField);
    mAUIManager->Update();
}

void CalChartFrame::OnCmdAbout(wxCommandEvent&) { CalChartSplash::About(); }

void CalChartFrame::OnCmdHelp(wxCommandEvent&) { CalChartSplash::Help(); }

void CalChartFrame::OnReportBug(wxCommandEvent&)
{
    // Create and show the bug report dialog, passing the current document if available
    auto* doc = dynamic_cast<CalChartDoc*>(GetDocument());
    BugReportDialog dialog(doc->GetConfiguration(), doc, this);
    dialog.ShowModal();
}

void CalChartFrame::OnShowDrawPerformance()
{
    // Create the dialog if it doesn't exist
    if (!mPerformanceDialog) {
        mPerformanceDialog = new PerformanceDialog(this, CalChart::PerformanceRegistry::GetGlobalPerformanceRegistry());
    }

    // Show and raise the dialog
    mPerformanceDialog->Show();
    mPerformanceDialog->Raise();
}

void CalChartFrame::OnExportDebugDump()
{
    // Get the show and create an animation
    auto* doc = GetShow();
    if (!doc) {
        wxMessageBox("No show is currently open.", "Export Debug Dump", wxOK | wxICON_INFORMATION, this);
        return;
    }

    auto& show = doc->GetCalChartShow();

    // Create animation from show (or use existing if available)
    CalChart::Animation animation(show);

    // Gather display information
    CalChart::DisplayInfo displayInfo;

    // Get DPI scaling
#if defined(__WXMSW__)
    displayInfo.dpi_scale = GetContentScaleFactor();
#elif defined(__WXMAC__)
    displayInfo.dpi_scale = GetContentScaleFactor();
#else
    displayInfo.dpi_scale = 1.0;
#endif

    // Get screen dimensions
    wxDisplay display(wxDisplay::GetFromWindow(this));
    wxRect screenRect = display.GetGeometry();
    displayInfo.screen_width = screenRect.GetWidth();
    displayInfo.screen_height = screenRect.GetHeight();

    // Get OS info
    displayInfo.os_name = wxPlatformInfo::Get().GetOperatingSystemFamilyName().utf8_string();
    displayInfo.os_version = wxPlatformInfo::Get().GetOperatingSystemDescription().utf8_string();

    // Create debug export data
    auto debugData = CalChart::DebugExportData::Create(show, animation, displayInfo);

    // Show file save dialog for compressed file
    wxFileDialog saveFileDialog(this, "Export Debug Dump", "", "calchart-debug-dump.json.gz",
        "Compressed JSON files (*.json.gz)|*.json.gz|All files (*.*)|*.*", wxFD_SAVE | wxFD_OVERWRITE_PROMPT);

    if (saveFileDialog.ShowModal() == wxID_CANCEL) {
        return;
    }

    // Compress the data
    auto compressedData = debugData.toCompressedBytes();
    if (compressedData.empty()) {
        wxMessageBox("Failed to compress debug data.", "Export Debug Dump", wxOK | wxICON_ERROR, this);
        return;
    }

    // Save compressed data to file
    std::string filePath = saveFileDialog.GetPath().utf8_string();
    std::ofstream outFile(filePath, std::ios::binary);
    if (!outFile) {
        wxMessageBox("Failed to open file for writing: " + filePath, "Export Debug Dump", wxOK | wxICON_ERROR, this);
        return;
    }

    outFile.write(reinterpret_cast<const char*>(compressedData.data()), compressedData.size());
    outFile.close();

    // Calculate and display compression ratio
    auto originalSize = debugData.toString().size();
    auto compressedSize = compressedData.size();
    double ratio = (1.0 - (static_cast<double>(compressedSize) / originalSize)) * 100.0;

    wxMessageBox(wxString::Format("Debug dump successfully exported to:\n%s\n\n"
                                  "Original size: %.2f MB\n"
                                  "Compressed size: %.2f MB\n"
                                  "Compression: %.1f%%",
                     filePath, originalSize / 1024.0 / 1024.0, compressedSize / 1024.0 / 1024.0, ratio),
        "Export Debug Dump", wxOK | wxICON_INFORMATION, this);
}

void CalChartFrame::OnCmd_prev_ss(wxCommandEvent&) { GetFieldView()->GoToPrevSheet(); }

void CalChartFrame::OnCmd_next_ss(wxCommandEvent&) { GetFieldView()->GoToNextSheet(); }

void CalChartFrame::OnCmd_box(wxCommandEvent&) { SetCurrentSelect(CalChart::Select::Box); }

void CalChartFrame::OnCmd_poly(wxCommandEvent&) { SetCurrentSelect(CalChart::Select::Poly); }

void CalChartFrame::OnCmd_lasso(wxCommandEvent&) { SetCurrentSelect(CalChart::Select::Lasso); }

void CalChartFrame::OnCmd_swap(wxCommandEvent&) { SetCurrentSelect(CalChart::Select::Swap); }

void CalChartFrame::OnCmd_curve(wxCommandEvent&)
{
    mCanvas->SetDrawingCurve(mSelectAndMoveToolBar->GetToolToggled(CALCHART__curve));
}

void CalChartFrame::OnCmd_move(wxCommandEvent&) { SetCurrentMove(CalChart::MoveMode::Normal); }

void CalChartFrame::OnCmd_shape_line(wxCommandEvent&) { SetCurrentMove(CalChart::MoveMode::ShapeLine); }

void CalChartFrame::OnCmd_shape_x(wxCommandEvent&) { SetCurrentMove(CalChart::MoveMode::ShapeX); }

void CalChartFrame::OnCmd_shape_cross(wxCommandEvent&) { SetCurrentMove(CalChart::MoveMode::ShapeCross); }

void CalChartFrame::OnCmd_shape_box(wxCommandEvent&) { SetCurrentMove(CalChart::MoveMode::ShapeRectangle); }

void CalChartFrame::OnCmd_shape_ellipse(wxCommandEvent&) { SetCurrentMove(CalChart::MoveMode::ShapeEllipse); }

void CalChartFrame::OnCmd_shape_draw(wxCommandEvent&) { SetCurrentMove(CalChart::MoveMode::ShapeDraw); }

void CalChartFrame::OnCmd_line(wxCommandEvent&) { SetCurrentMove(CalChart::MoveMode::MoveLine); }

void CalChartFrame::OnCmd_rot(wxCommandEvent&) { SetCurrentMove(CalChart::MoveMode::MoveRotate); }

void CalChartFrame::OnCmd_shear(wxCommandEvent&) { SetCurrentMove(CalChart::MoveMode::MoveShear); }

void CalChartFrame::OnCmd_reflect(wxCommandEvent&) { SetCurrentMove(CalChart::MoveMode::MoveReflect); }

void CalChartFrame::OnCmd_size(wxCommandEvent&) { SetCurrentMove(CalChart::MoveMode::MoveSize); }

void CalChartFrame::OnCmd_genius(wxCommandEvent&) { SetCurrentMove(CalChart::MoveMode::MoveGenius); }

void CalChartFrame::OnCmd_label_left(wxCommandEvent&) { GetFieldView()->DoSetPointsLabel(false); }

void CalChartFrame::OnCmd_label_right(wxCommandEvent&) { GetFieldView()->DoSetPointsLabel(true); }

void CalChartFrame::OnCmd_label_flip(wxCommandEvent&) { GetFieldView()->DoSetPointsLabelFlip(); }

void CalChartFrame::OnCmd_label_hide(wxCommandEvent&) { GetFieldView()->DoSetPointsLabelVisibility(false); }

void CalChartFrame::OnCmd_label_show(wxCommandEvent&) { GetFieldView()->DoSetPointsLabelVisibility(true); }

void CalChartFrame::OnCmd_label_visibility_toggle(wxCommandEvent&) { GetFieldView()->DoTogglePointsLabelVisibility(); }

void CalChartFrame::OnCmd_setsym0(wxCommandEvent&) { GetFieldView()->DoSetPointsSymbol(CalChart::SYMBOL_PLAIN); }

void CalChartFrame::OnCmd_setsym1(wxCommandEvent&) { GetFieldView()->DoSetPointsSymbol(CalChart::SYMBOL_SOL); }

void CalChartFrame::OnCmd_setsym2(wxCommandEvent&) { GetFieldView()->DoSetPointsSymbol(CalChart::SYMBOL_BKSL); }

void CalChartFrame::OnCmd_setsym3(wxCommandEvent&) { GetFieldView()->DoSetPointsSymbol(CalChart::SYMBOL_SL); }

void CalChartFrame::OnCmd_setsym4(wxCommandEvent&) { GetFieldView()->DoSetPointsSymbol(CalChart::SYMBOL_X); }

void CalChartFrame::OnCmd_setsym5(wxCommandEvent&) { GetFieldView()->DoSetPointsSymbol(CalChart::SYMBOL_SOLBKSL); }

void CalChartFrame::OnCmd_setsym6(wxCommandEvent&) { GetFieldView()->DoSetPointsSymbol(CalChart::SYMBOL_SOLSL); }

void CalChartFrame::OnCmd_setsym7(wxCommandEvent&) { GetFieldView()->DoSetPointsSymbol(CalChart::SYMBOL_SOLX); }

void CalChartFrame::OnChar(wxKeyEvent& event) { mCanvas->OnChar(event); }

void CalChartFrame::OnAddBackgroundImage()
{
    auto filename = wxLoadFileSelector("Select a background image",
        "BMP files (*.bmp)|*.bmp"
#if wxUSE_LIBPNG
        "|PNG files (*.png)|*.png"
#endif
#if wxUSE_LIBJPEG
        "|JPEG files (*.jpg)|*.jpg"
#endif
#if wxUSE_GIF
        "|GIF files (*.gif)|*.gif"
#endif
#if wxUSE_LIBTIFF
        "|TIFF files (*.tif)|*.tif"
#endif
#if wxUSE_PCX
        "|PCX files (*.pcx)|*.pcx"
#endif
    );
    if (!filename.empty()) {
        wxImage image;
        if (!image.LoadFile(filename)) {
            wxLogError("Couldn't load image from '%s'.", filename.c_str());
            return;
        }
        if (!GetFieldView()->AddBackgroundImage(image)) {
            wxLogError("Couldn't load image from '%s'.", filename.c_str());
            return;
        }
        GetFieldView()->DoPictureAdjustment(true);
        GetFieldView()->DoDrawBackground(true);
        mShowBackgroundImages->Check(true);
        mAdjustBackgroundImageMode->Check(true);
        mCanvas->Refresh();
    }
}

void CalChartFrame::OnAdjustBackgroundImageMode()
{
    bool toggle = !GetFieldView()->DoingPictureAdjustment();
    GetFieldView()->DoPictureAdjustment(toggle);
    mAdjustBackgroundImageMode->Check(toggle);
    if (toggle) {
        GetFieldView()->DoDrawBackground(toggle);
        mShowBackgroundImages->Check(toggle);
    }
    mCanvas->Refresh();
}

void CalChartFrame::OnShowBackgroundImages()
{
    bool toggle = !GetFieldView()->DoingDrawBackground();
    GetFieldView()->DoDrawBackground(toggle);
    mShowBackgroundImages->Check(toggle);
    if (!toggle) {
        GetFieldView()->DoPictureAdjustment(toggle);
        mAdjustBackgroundImageMode->Check(toggle);
    }
    mCanvas->Refresh();
}

void CalChartFrame::OnCmd_GhostOption(wxCommandEvent&)
{
    auto selection
        = static_cast<GhostSource>(static_cast<wxChoice*>(FindWindow(CALCHART__GhostControls))->GetSelection());
    return OnGhostOption(selection);
}

void CalChartFrame::OnGhostOption(GhostSource option)
{
    switch (option) {
    case GhostSource::disabled:
        GetFieldView()->SetGhostSource(GhostSource::disabled);
        break;
    case GhostSource::next:
        GetFieldView()->SetGhostSource(GhostSource::next);
        break;
    case GhostSource::previous:
        GetFieldView()->SetGhostSource(GhostSource::previous);
        break;
    case GhostSource::specific: {
        auto targetSheet = wxGetTextFromUser("Enter the sheet number to ghost:", "Ghost Sheet", "1", this);
        long targetSheetNum = 0;
        if (targetSheet.ToLong(&targetSheetNum)) {
            GetFieldView()->SetGhostSource(GhostSource::specific, static_cast<int>(targetSheetNum) - 1);
        } else {
            wxMessageBox("The input must be a number.", "Operation failed.");
        }
    } break;
    }
    refreshGhostOptionStates();
    GetCanvas()->Refresh();
}

void CalChartFrame::OnCmd_InstrumentSelection(wxCommandEvent&)
{
    auto choice = static_cast<wxChoice*>(FindWindow(CALCHART__InstrumentChoice));
    auto selection = choice->GetString(choice->GetSelection()).utf8_string();
    if (selection != "" && GetShow()) {
        GetShow()->SetSelectionList(GetShow()->MakeSelectByInstrument(selection));
    }
}

void CalChartFrame::OnCmd_SymbolSelection(wxCommandEvent&)
{
    auto choice = static_cast<wxChoice*>(FindWindow(CALCHART__SymbolChoice));
    auto selection = choice->GetString(choice->GetSelection()).utf8_string();
    if (selection != "" && GetShow()) {
        GetShow()->SetSelectionList(GetShow()->MakeSelectByInstrument(selection));
    }
}

void CalChartFrame::OnCmd_MarcherSelection(wxCommandEvent&)
{
    auto choice = static_cast<wxChoice*>(FindWindow(CALCHART__MarcherChoice));
    auto selection = choice->GetString(choice->GetSelection()).utf8_string();
    if (selection != "" && GetShow()) {
        GetShow()->SetSelectionList(GetShow()->MakeSelectByLabel(selection));
    }
}

void CalChartFrame::refreshGhostOptionStates()
{
    auto active = GetFieldView()->GetGhostModuleIsActive();
    mGhostOff->Enable(active);
    FieldControls::SetGhostChoice(mControls, static_cast<int>(GetFieldView()->GetGhostSource()));
}

void CalChartFrame::refreshInUse()
{
    // handle any changes to the instrument, and update the instrument selector
    auto instruments = GetShow()->GetPointsInstrument();
    auto currentInstruments = std::set(instruments.begin(), instruments.end());
    FieldControls::SetInstrumentsInUse(this, { currentInstruments.begin(), currentInstruments.end() });
    auto symbols = GetShow()->GetPointsSymbolOnCurrentSheet();
    auto currentsymbols = std::set(symbols.begin(), symbols.end());
    FieldControls::SetLabelsInUse(this, GetShow()->GetPointsLabel());
}

void CalChartFrame::OnAdjustViews(size_t which)
{
    ChangePaneVisibility(!mAUIManager->GetPane(mLookupSubWindows.at(which)).IsShown(), which);
}

void CalChartFrame::OnShowInformation()
{
    auto items = GetShow()->GetInfoLog();
    std::string text;
    for (const auto& s : items) {
        text += s + '\n';
    }
    wxMessageBox(text, "CalChart Show Information", wxOK | wxICON_INFORMATION, this);
}

void CalChartFrame::OnSwapAnimation() { ChangeMainFieldVisibility(!mMainFieldVisible); }

void CalChartFrame::OnLaunchViewerPreview()
{
    auto* doc = GetShow();
    if (!doc) {
        return;
    }

    ViewerPreviewDialog dialog(this, doc);
    dialog.ShowModal();
}

void CalChartFrame::AUIIsClose(wxAuiManagerEvent& event)
{
    auto which = mLookupSubWindowToIndex[event.GetPane()->window];
    ChangePaneVisibility(!mAUIManager->GetPane(event.GetPane()->window).IsShown(), which);
}

void CalChartFrame::ChangePaneVisibility(bool show, size_t which)
{
    if (which >= mLookupSubWindows.size()) {
        return;
    }
    auto name = kAUINames.at(which);
    if (show) {
        mAdjustPaneIndex.at(which)->SetItemLabel(std::string("Hide ") + name);
    } else {
        mAdjustPaneIndex.at(which)->SetItemLabel(std::string("Show ") + name);
    }
    mAUIManager->GetPane(mLookupSubWindows.at(which)).Show(show);
    mAUIManager->Update();
}

void CalChartFrame::ChangeMainFieldVisibility(bool show)
{
    mMainFieldVisible = show;
    if (mMainFieldVisible) {
        mViewSwapFieldAndAnimate->SetItemLabel("View Animation\tCTRL-RETURN");
    } else {
        mViewSwapFieldAndAnimate->SetItemLabel("View Field\tCTRL-RETURN");
    }
    ShowFieldAndHideAnimation(mMainFieldVisible);
}

void CalChartFrame::OnResetReferencePoint() { GetFieldView()->DoResetReferencePoint(); }

void CalChartFrame::OnCmd_ChangedColorPalette(wxCommandEvent&) { GetFieldView()->OnUpdate(nullptr); }

void CalChartFrame::OnSolveTransition()
{
    if (GetShow()) {
        TransitionSolverFrame* transitionSolver
            = new TransitionSolverFrame(static_cast<CalChartDoc*>(GetDocument()), this, wxID_ANY, "Transition Solver");
        transitionSolver->Show();
    }
}

// Append a show with file selector
void CalChartFrame::AppendShow()
{
    auto s = wxFileSelector("Append show", wxEmptyString, wxEmptyString, wxEmptyString, file_wild);
    if (s.IsEmpty()) {
        return;
    }
    auto shw = std::make_unique<CalChartDoc>();
    if (!shw->OnOpenDocument(s)) {
        (void)wxMessageBox("Error Opening show", "Load Error");
        return;
    }
    auto result = GetFieldView()->DoAppendShow(std::move(shw));
    if (result.has_value()) {
        (void)wxMessageBox(*result, "Append Error");
        return;
    }
}

// Append a show with file selector
void CalChartFrame::ImportContFile()
{
    if (auto s
        = wxFileSelector("Import Continuity", wxEmptyString, wxEmptyString, wxEmptyString, "*.txt").utf8_string();
        !s.empty()) {
        GetFieldView()->DoImportPrintableContinuity(s);
    }
}

std::pair<CalChart::Coord::units, CalChart::Coord::units> CalChartFrame::GridChoice() const
{
    return FieldControls::GridChoice(mControls);
}

std::pair<CalChart::Coord::units, CalChart::Coord::units> CalChartFrame::ToolGridChoice() const
{
    return FieldControls::ToolGridChoice(mControls);
}

void CalChartFrame::SetCurrentSelect(CalChart::Select select)
{
    // retoggle the tool because we want it to draw as selected
    int toggleID = (select == CalChart::Select::Poly) ? CALCHART__poly
        : (select == CalChart::Select::Lasso)         ? CALCHART__lasso
        : (select == CalChart::Select::Swap)          ? CALCHART__swap
                                                      : CALCHART__box;
    mSelectAndMoveToolBar->ToggleTool(toggleID, true);

    mCanvas->SetCurrentSelect(select);
}

void CalChartFrame::SetCurrentMove(CalChart::MoveMode type)
{
    ToolBarSetCurrentMove(type);
    mCanvas->SetCurrentMove(type);
}

// call by the canvas to inform that the move has been set.  Don't call back to canvas
void CalChartFrame::ToolBarSetCurrentMove(CalChart::MoveMode type)
{
    // retoggle the tool because we want it to draw as selected
    mSelectAndMoveToolBar->ToggleTool(CALCHART__move + toUType(type), true);
}

void CalChartFrame::SetMode()
{
    if (GetShow()) {
        ModeSetupDialog dialog(this, GetShow()->GetShowMode(), mConfig);
        if (dialog.ShowModal() == wxID_OK) {
            GetFieldView()->DoSetMode(dialog.GetShowMode());
        }
    }
}

void CalChartFrame::OnCmd_ReferenceNumber(wxCommandEvent& event)
{
    auto selection = static_cast<unsigned>(static_cast<wxChoice*>(FindWindow(event.GetId()))->GetSelection());
    if (selection == 0) {
        GetFieldView()->SetActiveReferencePoint(std::nullopt);
    } else {
        GetFieldView()->SetActiveReferencePoint(selection - 1);
    }
}

void CalChartFrame::OnEnableDrawPaths(wxCommandEvent& event)
{
    GetFieldView()->OnEnableDrawPaths(event.IsChecked());
    mDrawPaths->Check(event.IsChecked());
}

void CalChartFrame::zoom_callback(wxCommandEvent&)
{
    auto zoom_amount = FieldControls::GetZoomAmount(this);
    if (zoom_amount == 0) {
        zoom_amount = mCanvas->ZoomToFitFactor();
    }
    do_zoom(zoom_amount);
}

void CalChartFrame::OnZoomFit() { do_zoom(mCanvas->ZoomToFitFactor()); }

void CalChartFrame::OnCmd_ZoomIn(wxCommandEvent&) { OnZoomIn(); }

void CalChartFrame::OnZoomIn()
{
    // because zoom is truncated to 2 decimal places, make sure we at least increment by 1.
    auto original_zoom = mCanvas->GetZoom();
    auto new_zoom = original_zoom * 1.20;
    if ((new_zoom - original_zoom) < 0.01) {
        new_zoom += 0.01;
    }
    if (new_zoom < 10) {
        do_zoom(new_zoom);
    }
}

void CalChartFrame::OnCmd_ZoomOut(wxCommandEvent&) { OnZoomOut(); }

void CalChartFrame::OnZoomOut()
{
    auto new_zoom = mCanvas->GetZoom() * 0.8;
    if (new_zoom > 0.01) {
        do_zoom(new_zoom);
    }
}

void CalChartFrame::zoom_callback_textenter(wxCommandEvent& event)
{
    auto zoomtxt = static_cast<wxComboBox*>(FindWindow(event.GetId()))->GetValue();
    // strip the trailing '%' if it exists
    if (zoomtxt.Length() && (zoomtxt.Last() == '%')) {
        zoomtxt.RemoveLast();
    }
    double zoom_amount = 1.0;
    if (zoomtxt.ToDouble(&zoom_amount)) {
        zoom_amount /= 100.0;
    } else {
        wxMessageBox("Please enter a valid number\n", "Invalid number", wxICON_INFORMATION | wxOK);
        // return if not valid
        return;
    }
    do_zoom(zoom_amount);
}

void CalChartFrame::do_zoom(float zoom_amount)
{
    zoom_amount = ToolBarSetZoom(zoom_amount);
    mCanvas->SetZoomAroundCenter(zoom_amount);
}

float CalChartFrame::ToolBarSetZoom(float zoom_amount)
{
    zoom_amount = std::max(zoom_amount, 0.01f);
    FieldControls::SetZoomAmount(this, zoom_amount);
    mConfig.Set_FieldFrameZoom_3_6_0(zoom_amount);
    return zoom_amount;
}

std::string CalChartFrame::BeatStatusText() const
{
    auto name = GetShow()->GetSheetNameOnCurrentSheet();
    auto beats = GetShow()->GetSheetBeatsOnCurrentSheet();
    auto num = GetShow()->GetNumSheets();
    auto curr = GetFieldView()->GetCurrentSheetNum() + 1;
    auto tempo = GetShow()->GetSheetTempoOnCurrentSheet();

    return std::format(
        "{}{} of {} \"{:.32}\" {} beats at {} bpm", GetShow()->IsModified() ? "* " : "", curr, num, name, beats, tempo);
}

std::string CalChartFrame::PointStatusText() const
{
    auto const* show = GetShow();
    auto sl = show->GetSelectionList();
    std::string result = std::format("{} of {}", show->GetSelectionList().size(), show->GetNumPoints());
    std::set<std::string> instruments;
    std::transform(sl.begin(), sl.end(), std::inserter(instruments, instruments.begin()),
        [&show](auto&& i) { return show->GetPointInstrument(i); });
    if (instruments.size()) {
        result += " [ ";
        auto firstTime = true;
        for (auto&& i : instruments) {
            if (!firstTime) {
                result += ", ";
            }
            firstTime = false;
            result += i;
        }
        result += " ]";
    }
    return result;
}

void CalChartFrame::OnUpdate()
{
    SetStatusText(BeatStatusText(), 1);
    SetStatusText(PointStatusText(), 2);

    SetTitle(GetDocument()->GetUserReadableName());
    mCanvas->Refresh();

    mContinuityBrowser->OnUpdate();
    mFieldThumbnailBrowser->OnUpdate();
    mAnimationErrorsPanel->OnUpdate();
    mAnimationPanel->OnUpdate();
    mPrintContinuityEditor->OnUpdate();

    mShadowAnimationPanel->OnUpdate();

    refreshInUse();
}

const CalChartView* CalChartFrame::GetFieldView() const { return static_cast<const CalChartView*>(GetView()); }

CalChartView* CalChartFrame::GetFieldView() { return static_cast<CalChartView*>(GetView()); }

const CalChartDoc* CalChartFrame::GetShow() const { return static_cast<const CalChartDoc*>(GetDocument()); }

CalChartDoc* CalChartFrame::GetShow() { return static_cast<CalChartDoc*>(GetDocument()); }

void CalChartFrame::SetViewsOnComponents(CalChartView* view)
{
    mCanvas->SetView(view);
    mContinuityBrowser->SetHandlers(CreateContinuityBrowserHandlers(view));
    mFieldThumbnailBrowser->SetHandlers(CreateFieldThumbnailBrowserHandlers(view));
    mAnimationErrorsPanel->SetHandlers(CreateAnimationErrorsPanelHandlers(view));
    mAnimationPanel->SetView(view);
    mPrintContinuityEditor->SetHandlers(CreatePrintContinuityEditorHandlers(view));
    mShadowAnimationPanel->SetView(view);
}
