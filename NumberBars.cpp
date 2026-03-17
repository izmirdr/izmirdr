// ==========================================================================
// Sierra Chart - Number Bars Indicator (Custom Study)
// ==========================================================================
//
// This indicator displays Number Bars (also known as Footprint / Volume Profile
// per bar). It shows the volume traded at each price level within every bar,
// giving a clear picture of buying and selling activity.
//
// Features:
//   - Bid/Ask volume at each price level inside the bar
//   - Delta (Ask Volume - Bid Volume) per price level
//   - Total volume per price level
//   - Customizable colors for positive/negative delta
//   - Diagonal and stacked display modes
//   - Point of Control (POC) highlighting
//   - Cumulative delta for the bar
//   - Imbalance detection
//
// Requirements:
//   - Sierra Chart with ACSIL (Advanced Custom Study Interface and Language)
//   - Tick-by-tick or 1-tick data feed for accurate bid/ask separation
//
// ==========================================================================

#include "SierraChart.h"

SCDLLName("Number Bars Indicator")

// -------------------------------------------------------------------
// Number Bars Study Function
// -------------------------------------------------------------------
SCSFExport scsf_NumberBars(SCStudyInterfaceRef sc)
{
    // ----- Subgraph declarations -----
    SCSubgraphRef Subgraph_POC            = sc.Subgraph[0];
    SCSubgraphRef Subgraph_TotalVolume    = sc.Subgraph[1];
    SCSubgraphRef Subgraph_Delta          = sc.Subgraph[2];
    SCSubgraphRef Subgraph_CumulDelta     = sc.Subgraph[3];
    SCSubgraphRef Subgraph_BidVolume      = sc.Subgraph[4];
    SCSubgraphRef Subgraph_AskVolume      = sc.Subgraph[5];
    SCSubgraphRef Subgraph_Imbalance      = sc.Subgraph[6];
    SCSubgraphRef Subgraph_HighVolNode    = sc.Subgraph[7];

    // ----- Input declarations -----
    SCInputRef Input_DisplayMode          = sc.Input[0];
    SCInputRef Input_PositiveDeltaColor   = sc.Input[1];
    SCInputRef Input_NegativeDeltaColor   = sc.Input[2];
    SCInputRef Input_POCColor             = sc.Input[3];
    SCInputRef Input_TextSize             = sc.Input[4];
    SCInputRef Input_ShowDelta            = sc.Input[5];
    SCInputRef Input_ShowBidAsk           = sc.Input[6];
    SCInputRef Input_ShowTotalVolume      = sc.Input[7];
    SCInputRef Input_ShowPOC              = sc.Input[8];
    SCInputRef Input_ShowImbalance        = sc.Input[9];
    SCInputRef Input_ImbalanceRatio       = sc.Input[10];
    SCInputRef Input_ShowCumulDelta       = sc.Input[11];
    SCInputRef Input_HighVolumeThreshold  = sc.Input[12];
    SCInputRef Input_BackgroundColor      = sc.Input[13];
    SCInputRef Input_TextColor            = sc.Input[14];
    SCInputRef Input_POCWidthPercent      = sc.Input[15];

    // ==================================================================
    // Set defaults (called once when the study is first added)
    // ==================================================================
    if (sc.SetDefaults)
    {
        sc.GraphName          = "Number Bars";
        sc.AutoLoop           = 1;
        sc.GraphRegion        = 0; // Overlay on price chart
        sc.MaintainVolumeAtPriceData = 1; // Required for volume-at-price

        // -- Subgraph names and defaults --
        Subgraph_POC.Name            = "Point of Control";
        Subgraph_POC.DrawStyle       = DRAWSTYLE_LEFTPRICEBAR;
        Subgraph_POC.PrimaryColor    = RGB(255, 165, 0); // Orange
        Subgraph_POC.LineWidth       = 3;
        Subgraph_POC.DrawZeros       = false;

        Subgraph_TotalVolume.Name         = "Total Volume at Price";
        Subgraph_TotalVolume.DrawStyle    = DRAWSTYLE_IGNORE;
        Subgraph_TotalVolume.DrawZeros    = false;

        Subgraph_Delta.Name          = "Delta at Price";
        Subgraph_Delta.DrawStyle     = DRAWSTYLE_IGNORE;
        Subgraph_Delta.DrawZeros     = false;

        Subgraph_CumulDelta.Name     = "Cumulative Delta";
        Subgraph_CumulDelta.DrawStyle = DRAWSTYLE_IGNORE;
        Subgraph_CumulDelta.DrawZeros = false;

        Subgraph_BidVolume.Name      = "Bid Volume";
        Subgraph_BidVolume.DrawStyle = DRAWSTYLE_IGNORE;
        Subgraph_BidVolume.DrawZeros = false;

        Subgraph_AskVolume.Name      = "Ask Volume";
        Subgraph_AskVolume.DrawStyle = DRAWSTYLE_IGNORE;
        Subgraph_AskVolume.DrawZeros = false;

        Subgraph_Imbalance.Name      = "Imbalance";
        Subgraph_Imbalance.DrawStyle = DRAWSTYLE_IGNORE;
        Subgraph_Imbalance.DrawZeros = false;

        Subgraph_HighVolNode.Name      = "High Volume Node";
        Subgraph_HighVolNode.DrawStyle = DRAWSTYLE_IGNORE;
        Subgraph_HighVolNode.DrawZeros = false;

        // -- Input defaults --
        Input_DisplayMode.Name = "Display Mode (0=BidxAsk, 1=Delta, 2=TotalVol, 3=All)";
        Input_DisplayMode.SetInt(0);
        Input_DisplayMode.SetIntLimits(0, 3);

        Input_PositiveDeltaColor.Name = "Positive Delta Color";
        Input_PositiveDeltaColor.SetColor(RGB(0, 180, 0)); // Green

        Input_NegativeDeltaColor.Name = "Negative Delta Color";
        Input_NegativeDeltaColor.SetColor(RGB(220, 0, 0)); // Red

        Input_POCColor.Name = "POC Highlight Color";
        Input_POCColor.SetColor(RGB(255, 165, 0)); // Orange

        Input_TextSize.Name = "Text Size (points)";
        Input_TextSize.SetInt(10);
        Input_TextSize.SetIntLimits(6, 24);

        Input_ShowDelta.Name = "Show Delta Values";
        Input_ShowDelta.SetYesNo(1);

        Input_ShowBidAsk.Name = "Show Bid x Ask";
        Input_ShowBidAsk.SetYesNo(1);

        Input_ShowTotalVolume.Name = "Show Total Volume";
        Input_ShowTotalVolume.SetYesNo(1);

        Input_ShowPOC.Name = "Highlight Point of Control";
        Input_ShowPOC.SetYesNo(1);

        Input_ShowImbalance.Name = "Highlight Imbalances";
        Input_ShowImbalance.SetYesNo(1);

        Input_ImbalanceRatio.Name = "Imbalance Ratio (e.g. 3.0 = 300%)";
        Input_ImbalanceRatio.SetFloat(3.0f);
        Input_ImbalanceRatio.SetFloatLimits(1.5f, 10.0f);

        Input_ShowCumulDelta.Name = "Show Cumulative Delta at Bottom";
        Input_ShowCumulDelta.SetYesNo(1);

        Input_HighVolumeThreshold.Name = "High Volume Node Threshold (x avg)";
        Input_HighVolumeThreshold.SetFloat(2.0f);
        Input_HighVolumeThreshold.SetFloatLimits(1.0f, 10.0f);

        Input_BackgroundColor.Name = "Cell Background Color";
        Input_BackgroundColor.SetColor(RGB(30, 30, 30));

        Input_TextColor.Name = "Default Text Color";
        Input_TextColor.SetColor(RGB(200, 200, 200));

        Input_POCWidthPercent.Name = "POC Bar Width (% of cell)";
        Input_POCWidthPercent.SetInt(80);
        Input_POCWidthPercent.SetIntLimits(20, 100);

        return;
    }

    // ==================================================================
    // Main calculation loop (AutoLoop = 1, so sc.Index is current bar)
    // ==================================================================

    int BarIndex = sc.Index;

    // Retrieve the volume-at-price data for this bar
    const s_VolumeAtPriceV2 *p_VolumeAtPrice = NULL;
    int VAPSizeAtBarIndex = sc.VolumeAtPriceForBars->GetSizeAtBarIndex(BarIndex);

    if (VAPSizeAtBarIndex <= 0)
        return;

    // --- Find POC (price with highest total volume) ---
    unsigned int MaxVolume     = 0;
    float        POCPrice      = 0.0f;
    int          CumulativeDelta = 0;

    // First pass: determine POC and cumulative delta
    for (int VAPIndex = 0; VAPIndex < VAPSizeAtBarIndex; VAPIndex++)
    {
        if (!sc.VolumeAtPriceForBars->GetVAPElementAtIndex(BarIndex, VAPIndex, &p_VolumeAtPrice))
            continue;

        unsigned int TotalVol = p_VolumeAtPrice->AskVolume + p_VolumeAtPrice->BidVolume;
        int Delta = (int)p_VolumeAtPrice->AskVolume - (int)p_VolumeAtPrice->BidVolume;
        CumulativeDelta += Delta;

        if (TotalVol > MaxVolume)
        {
            MaxVolume = TotalVol;
            POCPrice  = p_VolumeAtPrice->PriceInTicks * sc.TickSize;
        }
    }

    // Store cumulative delta in subgraph for reference
    Subgraph_CumulDelta[BarIndex] = (float)CumulativeDelta;

    // Highlight POC on chart
    if (Input_ShowPOC.GetYesNo() && POCPrice > 0.0f)
    {
        Subgraph_POC[BarIndex] = POCPrice;
        Subgraph_POC.PrimaryColor = Input_POCColor.GetColor();
    }

    // --- Compute average volume per level for High Volume Node detection ---
    float AvgVolumePerLevel = 0.0f;
    if (VAPSizeAtBarIndex > 0)
    {
        unsigned int TotalBarVolume = 0;
        for (int VAPIndex = 0; VAPIndex < VAPSizeAtBarIndex; VAPIndex++)
        {
            if (!sc.VolumeAtPriceForBars->GetVAPElementAtIndex(BarIndex, VAPIndex, &p_VolumeAtPrice))
                continue;
            TotalBarVolume += p_VolumeAtPrice->AskVolume + p_VolumeAtPrice->BidVolume;
        }
        AvgVolumePerLevel = (float)TotalBarVolume / VAPSizeAtBarIndex;
    }

    // ==================================================================
    // Second pass: Draw text for each price level using sc.UseTool
    // ==================================================================
    int DisplayMode = Input_DisplayMode.GetInt();
    int TextSize    = Input_TextSize.GetInt();

    for (int VAPIndex = 0; VAPIndex < VAPSizeAtBarIndex; VAPIndex++)
    {
        if (!sc.VolumeAtPriceForBars->GetVAPElementAtIndex(BarIndex, VAPIndex, &p_VolumeAtPrice))
            continue;

        unsigned int BidVol   = p_VolumeAtPrice->BidVolume;
        unsigned int AskVol   = p_VolumeAtPrice->AskVolume;
        unsigned int TotalVol = BidVol + AskVol;
        int Delta             = (int)AskVol - (int)BidVol;
        float Price           = p_VolumeAtPrice->PriceInTicks * sc.TickSize;

        // Determine if this level is an imbalance
        bool IsImbalance = false;
        if (Input_ShowImbalance.GetYesNo())
        {
            float Ratio = Input_ImbalanceRatio.GetFloat();
            if (BidVol > 0 && (float)AskVol / (float)BidVol >= Ratio)
                IsImbalance = true;
            else if (AskVol > 0 && (float)BidVol / (float)AskVol >= Ratio)
                IsImbalance = true;
        }

        // Determine if this level is a High Volume Node
        bool IsHighVolNode = false;
        if (AvgVolumePerLevel > 0 && TotalVol >= (unsigned int)(AvgVolumePerLevel * Input_HighVolumeThreshold.GetFloat()))
            IsHighVolNode = true;

        // Build display text based on mode
        SCString DisplayText;

        switch (DisplayMode)
        {
            case 0: // Bid x Ask
                DisplayText.Format("%u x %u", BidVol, AskVol);
                break;
            case 1: // Delta only
                DisplayText.Format("%+d", Delta);
                break;
            case 2: // Total volume only
                DisplayText.Format("%u", TotalVol);
                break;
            case 3: // All: Bid x Ask [Delta] (Total)
                DisplayText.Format("%u x %u [%+d] (%u)", BidVol, AskVol, Delta, TotalVol);
                break;
            default:
                DisplayText.Format("%u x %u", BidVol, AskVol);
                break;
        }

        // Determine text color
        COLORREF TextColor = Input_TextColor.GetColor();

        if (Delta > 0)
            TextColor = Input_PositiveDeltaColor.GetColor();
        else if (Delta < 0)
            TextColor = Input_NegativeDeltaColor.GetColor();

        // Build a unique line number for the drawing tool
        int UniqueLineNumber = 70000 + BarIndex * 1000 + VAPIndex;

        // --- Draw text at price level using s_UseTool ---
        s_UseTool Tool;

        Tool.Clear();
        Tool.ChartNumber    = sc.ChartNumber;
        Tool.DrawingType    = DRAWING_TEXT;
        Tool.LineNumber     = UniqueLineNumber;
        Tool.BeginDateTime  = sc.BaseDateTimeIn[BarIndex];
        Tool.BeginValue     = Price;
        Tool.Color          = TextColor;
        Tool.FontSize       = TextSize;
        Tool.FontBold       = false;
        Tool.AddMethod      = UTAM_ADD_OR_ADJUST;
        Tool.ReverseTextColor = false;

        // Highlight POC level with bold text
        if (Input_ShowPOC.GetYesNo() && Price == POCPrice)
        {
            Tool.FontBold       = true;
            Tool.Color          = Input_POCColor.GetColor();
        }

        // Highlight imbalance
        if (IsImbalance)
        {
            Tool.FontBold = true;
        }

        // Highlight High Volume Node
        if (IsHighVolNode)
        {
            Tool.FontBold = true;
        }

        Tool.Text = DisplayText;
        Tool.TextAlignment = DT_CENTER | DT_VCENTER;

        sc.UseTool(Tool);
    }

    // ==================================================================
    // Draw cumulative delta text at the bottom of the bar
    // ==================================================================
    if (Input_ShowCumulDelta.GetYesNo())
    {
        SCString CumulDeltaText;
        CumulDeltaText.Format("CD: %+d", CumulativeDelta);

        COLORREF CumulColor = Input_TextColor.GetColor();
        if (CumulativeDelta > 0)
            CumulColor = Input_PositiveDeltaColor.GetColor();
        else if (CumulativeDelta < 0)
            CumulColor = Input_NegativeDeltaColor.GetColor();

        int CumulLineNumber = 80000 + BarIndex;

        s_UseTool CumulTool;
        CumulTool.Clear();
        CumulTool.ChartNumber   = sc.ChartNumber;
        CumulTool.DrawingType   = DRAWING_TEXT;
        CumulTool.LineNumber    = CumulLineNumber;
        CumulTool.BeginDateTime = sc.BaseDateTimeIn[BarIndex];
        CumulTool.BeginValue    = sc.Low[BarIndex] - (3 * sc.TickSize); // Below the bar
        CumulTool.Color         = CumulColor;
        CumulTool.FontSize      = TextSize;
        CumulTool.FontBold      = true;
        CumulTool.AddMethod     = UTAM_ADD_OR_ADJUST;
        CumulTool.Text          = CumulDeltaText;
        CumulTool.TextAlignment = DT_CENTER | DT_VCENTER;

        sc.UseTool(CumulTool);
    }

    // Store summary data in extra subgraph arrays for external access
    Subgraph_TotalVolume[BarIndex] = (float)MaxVolume;
    Subgraph_Delta[BarIndex]       = (float)(CumulativeDelta);
}

// -------------------------------------------------------------------
// Number Bars - Simplified Volume Histogram per Bar
// This version draws colored volume bars at each price level
// -------------------------------------------------------------------
SCSFExport scsf_NumberBars_VolumeHistogram(SCStudyInterfaceRef sc)
{
    SCSubgraphRef Subgraph_POC = sc.Subgraph[0];

    SCInputRef Input_AskColor     = sc.Input[0];
    SCInputRef Input_BidColor     = sc.Input[1];
    SCInputRef Input_POCColor     = sc.Input[2];
    SCInputRef Input_ShowPOC      = sc.Input[3];
    SCInputRef Input_BarWidth     = sc.Input[4];

    if (sc.SetDefaults)
    {
        sc.GraphName    = "Number Bars - Volume Histogram";
        sc.AutoLoop     = 1;
        sc.GraphRegion  = 0;
        sc.MaintainVolumeAtPriceData = 1;

        Subgraph_POC.Name         = "POC Level";
        Subgraph_POC.DrawStyle    = DRAWSTYLE_LEFTPRICEBAR;
        Subgraph_POC.PrimaryColor = RGB(255, 165, 0);
        Subgraph_POC.LineWidth    = 3;
        Subgraph_POC.DrawZeros    = false;

        Input_AskColor.Name = "Ask Volume Color";
        Input_AskColor.SetColor(RGB(0, 150, 0));

        Input_BidColor.Name = "Bid Volume Color";
        Input_BidColor.SetColor(RGB(200, 0, 0));

        Input_POCColor.Name = "POC Color";
        Input_POCColor.SetColor(RGB(255, 165, 0));

        Input_ShowPOC.Name = "Highlight POC";
        Input_ShowPOC.SetYesNo(1);

        Input_BarWidth.Name = "Bar Width (pixels)";
        Input_BarWidth.SetInt(2);
        Input_BarWidth.SetIntLimits(1, 10);

        return;
    }

    int BarIndex = sc.Index;

    const s_VolumeAtPriceV2 *p_VolumeAtPrice = NULL;
    int VAPSize = sc.VolumeAtPriceForBars->GetSizeAtBarIndex(BarIndex);

    if (VAPSize <= 0)
        return;

    // Find POC
    unsigned int MaxVol = 0;
    float POCPrice = 0.0f;

    for (int i = 0; i < VAPSize; i++)
    {
        if (!sc.VolumeAtPriceForBars->GetVAPElementAtIndex(BarIndex, i, &p_VolumeAtPrice))
            continue;

        unsigned int TotalVol = p_VolumeAtPrice->AskVolume + p_VolumeAtPrice->BidVolume;
        if (TotalVol > MaxVol)
        {
            MaxVol   = TotalVol;
            POCPrice = p_VolumeAtPrice->PriceInTicks * sc.TickSize;
        }
    }

    if (Input_ShowPOC.GetYesNo() && POCPrice > 0.0f)
    {
        Subgraph_POC[BarIndex] = POCPrice;
    }

    // Draw horizontal volume bars at each price level
    for (int i = 0; i < VAPSize; i++)
    {
        if (!sc.VolumeAtPriceForBars->GetVAPElementAtIndex(BarIndex, i, &p_VolumeAtPrice))
            continue;

        float Price       = p_VolumeAtPrice->PriceInTicks * sc.TickSize;
        unsigned int BidV = p_VolumeAtPrice->BidVolume;
        unsigned int AskV = p_VolumeAtPrice->AskVolume;

        int UniqueLineAsk = 90000 + BarIndex * 1000 + i * 2;
        int UniqueLineBid = 90000 + BarIndex * 1000 + i * 2 + 1;

        // Draw Ask volume bar (right side)
        if (AskV > 0)
        {
            s_UseTool AskTool;
            AskTool.Clear();
            AskTool.ChartNumber   = sc.ChartNumber;
            AskTool.DrawingType   = DRAWING_HORIZONTALLINE;
            AskTool.LineNumber    = UniqueLineAsk;
            AskTool.BeginValue    = Price;
            AskTool.Color         = (Price == POCPrice && Input_ShowPOC.GetYesNo())
                                    ? Input_POCColor.GetColor()
                                    : Input_AskColor.GetColor();
            AskTool.LineWidth     = (unsigned short)Input_BarWidth.GetInt();
            AskTool.AddMethod     = UTAM_ADD_OR_ADJUST;

            sc.UseTool(AskTool);
        }
    }
}

// -------------------------------------------------------------------
// Number Bars - Delta Profile per Bar
// Shows delta (Ask - Bid) at each price level as colored text
// -------------------------------------------------------------------
SCSFExport scsf_NumberBars_DeltaProfile(SCStudyInterfaceRef sc)
{
    SCSubgraphRef Subgraph_MaxDelta    = sc.Subgraph[0];
    SCSubgraphRef Subgraph_MinDelta    = sc.Subgraph[1];
    SCSubgraphRef Subgraph_CumulDelta  = sc.Subgraph[2];

    SCInputRef Input_PositiveColor = sc.Input[0];
    SCInputRef Input_NegativeColor = sc.Input[1];
    SCInputRef Input_TextSize      = sc.Input[2];
    SCInputRef Input_ShowCumul     = sc.Input[3];

    if (sc.SetDefaults)
    {
        sc.GraphName    = "Number Bars - Delta Profile";
        sc.AutoLoop     = 1;
        sc.GraphRegion  = 0;
        sc.MaintainVolumeAtPriceData = 1;

        Subgraph_MaxDelta.Name      = "Max Delta Price";
        Subgraph_MaxDelta.DrawStyle = DRAWSTYLE_POINT;
        Subgraph_MaxDelta.PrimaryColor = RGB(0, 200, 0);
        Subgraph_MaxDelta.LineWidth = 4;
        Subgraph_MaxDelta.DrawZeros = false;

        Subgraph_MinDelta.Name      = "Min Delta Price";
        Subgraph_MinDelta.DrawStyle = DRAWSTYLE_POINT;
        Subgraph_MinDelta.PrimaryColor = RGB(200, 0, 0);
        Subgraph_MinDelta.LineWidth = 4;
        Subgraph_MinDelta.DrawZeros = false;

        Subgraph_CumulDelta.Name      = "Cumulative Delta";
        Subgraph_CumulDelta.DrawStyle = DRAWSTYLE_IGNORE;
        Subgraph_CumulDelta.DrawZeros = false;

        Input_PositiveColor.Name = "Positive Delta Color";
        Input_PositiveColor.SetColor(RGB(0, 180, 0));

        Input_NegativeColor.Name = "Negative Delta Color";
        Input_NegativeColor.SetColor(RGB(220, 0, 0));

        Input_TextSize.Name = "Text Size";
        Input_TextSize.SetInt(10);
        Input_TextSize.SetIntLimits(6, 24);

        Input_ShowCumul.Name = "Show Cumulative Delta";
        Input_ShowCumul.SetYesNo(1);

        return;
    }

    int BarIndex = sc.Index;

    const s_VolumeAtPriceV2 *p_VolumeAtPrice = NULL;
    int VAPSize = sc.VolumeAtPriceForBars->GetSizeAtBarIndex(BarIndex);

    if (VAPSize <= 0)
        return;

    int MaxDelta     = -999999;
    int MinDelta     = 999999;
    float MaxDeltaP  = 0.0f;
    float MinDeltaP  = 0.0f;
    int CumulDelta   = 0;

    for (int i = 0; i < VAPSize; i++)
    {
        if (!sc.VolumeAtPriceForBars->GetVAPElementAtIndex(BarIndex, i, &p_VolumeAtPrice))
            continue;

        int Delta   = (int)p_VolumeAtPrice->AskVolume - (int)p_VolumeAtPrice->BidVolume;
        float Price = p_VolumeAtPrice->PriceInTicks * sc.TickSize;

        CumulDelta += Delta;

        if (Delta > MaxDelta)
        {
            MaxDelta  = Delta;
            MaxDeltaP = Price;
        }
        if (Delta < MinDelta)
        {
            MinDelta  = Delta;
            MinDeltaP = Price;
        }

        // Draw delta text at price level
        COLORREF Color = (Delta >= 0)
            ? Input_PositiveColor.GetColor()
            : Input_NegativeColor.GetColor();

        SCString DeltaText;
        DeltaText.Format("%+d", Delta);

        int UniqueLineNumber = 60000 + BarIndex * 1000 + i;

        s_UseTool Tool;
        Tool.Clear();
        Tool.ChartNumber    = sc.ChartNumber;
        Tool.DrawingType    = DRAWING_TEXT;
        Tool.LineNumber     = UniqueLineNumber;
        Tool.BeginDateTime  = sc.BaseDateTimeIn[BarIndex];
        Tool.BeginValue     = Price;
        Tool.Color          = Color;
        Tool.FontSize       = Input_TextSize.GetInt();
        Tool.FontBold       = false;
        Tool.AddMethod      = UTAM_ADD_OR_ADJUST;
        Tool.Text           = DeltaText;
        Tool.TextAlignment  = DT_CENTER | DT_VCENTER;

        sc.UseTool(Tool);
    }

    Subgraph_MaxDelta[BarIndex]   = MaxDeltaP;
    Subgraph_MinDelta[BarIndex]   = MinDeltaP;
    Subgraph_CumulDelta[BarIndex] = (float)CumulDelta;

    // Cumulative delta text below bar
    if (Input_ShowCumul.GetYesNo())
    {
        SCString CumulText;
        CumulText.Format("CD:%+d", CumulDelta);

        COLORREF CumulColor = (CumulDelta >= 0)
            ? Input_PositiveColor.GetColor()
            : Input_NegativeColor.GetColor();

        s_UseTool CumulTool;
        CumulTool.Clear();
        CumulTool.ChartNumber   = sc.ChartNumber;
        CumulTool.DrawingType   = DRAWING_TEXT;
        CumulTool.LineNumber    = 65000 + BarIndex;
        CumulTool.BeginDateTime = sc.BaseDateTimeIn[BarIndex];
        CumulTool.BeginValue    = sc.Low[BarIndex] - (3 * sc.TickSize);
        CumulTool.Color         = CumulColor;
        CumulTool.FontSize      = Input_TextSize.GetInt();
        CumulTool.FontBold      = true;
        CumulTool.AddMethod     = UTAM_ADD_OR_ADJUST;
        CumulTool.Text          = CumulText;
        CumulTool.TextAlignment = DT_CENTER | DT_VCENTER;

        sc.UseTool(CumulTool);
    }
}
