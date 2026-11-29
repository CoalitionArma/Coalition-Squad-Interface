//------------------------------------------------------------------------------------------------
//!
//! \Author: 		Njpatman
//! \Last Updated: 	2026-11-28
//! \Source: 		Coalition Squad Interface
//!	\Description: 	Talking bars (CSI_TalkingBars.layout): five bars that jump to random heights out from their
//! 				middle line, the middle one tallest, shown in place of an icon while a player talks.
//! 				Created beside the icon in its Overlay (GetOrCreate) and following its visibility, opacity, color
//! 				and size.
//!
//------------------------------------------------------------------------------------------------
class CSI_TalkingBarsComponent : SCR_ScriptedWidgetComponent
{
//=============================================================================================================================================================================================================================================================================================================================================================
//	 CONSTANTS
//=============================================================================================================================================================================================================================================================================================================================================================

	static const ResourceName LAYOUT = "{C6BD3BFE2CA9CDBB}UI/Layouts/WidgetLibrary/CSI_TalkingBars.layout";
	protected static const string ROOT_WIDGET_NAME = "TalkingBars";
	protected static const string BAR_WIDGET_NAME = "Bar";	//!< Bar0 to Bar4, left to right

	// Sizes in sixteenths of the icon, drawn at BARS_SCALE
	protected static const float ICON_UNITS = 16;
	protected static const float BARS_SCALE = 0.85;
	protected static const float BAR_WIDTH = 2;
	protected static const float BAR_GAP = 1;

	// Per bar, left to right
	protected static const ref array<float> BAR_HEIGHTS = {5.0, 7.0, 9.0, 7.0, 5.0};				//!< tallest, in sixteenths of the icon

	protected static const float SHORTEST = 0.25;	//!< share of its tallest height a bar shrinks to
	protected static const float STEP_MIN = 0.07;	//!< shortest time in s a bar takes to reach its next random height
	protected static const float STEP_MAX = 0.16;	//!< longest time in s a bar takes to reach its next random height
	protected static const int CLOCK_WRAP_MS = 3600000;	//!< the clock restarts hourly, keeping float precision
	protected static const int ANIMATE_INTERVAL_MS = 16;	//!< ~60 updates a second, smooth enough for the quick random steps

//=============================================================================================================================================================================================================================================================================================================================================================
//	 RUNTIME VARIABLES
//=============================================================================================================================================================================================================================================================================================================================================================

	protected ImageWidget m_wIcon;	//!< icon the bars stand in for
	protected ref array<ImageWidget> m_aBars = {};
	protected bool m_bHasAllBars;	//!< Bar0 to Bar4 were found
	protected bool m_bActive;

	// Last values set (Animate)
	protected int m_iAnimatedAtMs;
	protected float m_fUnit = -1;	//!< icon size / ICON_UNITS the bar widths and gaps were set for
	protected float m_fOpacity = -1;
	protected int m_iColor;

	// Per bar: the step from one random height (share of its tallest) to the next
	protected ref array<float> m_aStepFrom = {};
	protected ref array<float> m_aStepTo = {};
	protected ref array<float> m_aStepStart = {};	//!< s on the wrapped clock
	protected ref array<float> m_aStepLength = {};	//!< s

//=============================================================================================================================================================================================================================================================================================================================================================
//	 INITIALIZATION
//=============================================================================================================================================================================================================================================================================================================================================================

	//------------------------------------------------------------------------------------------------
	override void HandlerAttached(Widget w)
	{
		super.HandlerAttached(w);

		for (int i, count = BAR_HEIGHTS.Count(); i < count; i++)
		{
			ImageWidget bar = ImageWidget.Cast(w.FindAnyWidget(BAR_WIDGET_NAME + i.ToString()));
			if (bar)
				m_aBars.Insert(bar);
		}

		m_bHasAllBars = m_aBars.Count() == BAR_HEIGHTS.Count();
		foreach (ImageWidget bar : m_aBars)
		{
			m_aStepFrom.Insert(SHORTEST);
			m_aStepTo.Insert(SHORTEST);
			m_aStepStart.Insert(0);
			m_aStepLength.Insert(0);
		}
		if (!m_bHasAllBars)
		{
			int lastBar = BAR_HEIGHTS.Count() - 1;
			PrintFormat("CSI_TalkingBarsComponent: expected images '%1' to '%2', the bars won't animate", BAR_WIDGET_NAME + "0", BAR_WIDGET_NAME + lastBar.ToString(), level: LogLevel.WARNING);
		}

		// Shown by SetActive; visible in the layout for editing
		if (!SCR_Global.IsEditMode())
			w.SetVisible(false);
	}

	//------------------------------------------------------------------------------------------------
	override void HandlerDeattached(Widget w)
	{
		if (m_bActive && GetGame())
			GetGame().GetCallqueue().Remove(Animate);

		super.HandlerDeattached(w);
	}

//=============================================================================================================================================================================================================================================================================================================================================================
//	 ANIMATION
//=============================================================================================================================================================================================================================================================================================================================================================

	//------------------------------------------------------------------------------------------------
	//! \param[in] active true shows and animates the bars (at most every ANIMATE_INTERVAL_MS), false hides them
	void SetActive(bool active)
	{
		if (active == m_bActive)
			return;

		m_bActive = active;
		if (active)
		{
			// Shown and set on the first Animate
			m_iAnimatedAtMs = System.GetTickCount() - ANIMATE_INTERVAL_MS;
			m_fOpacity = -1;
			m_iColor = 0;

			// Every bar starts low and heads for its first random height
			float time = GetClockTime();
			foreach (int i, ImageWidget bar : m_aBars)
			{
				m_aStepTo[i] = SHORTEST;
				StartStep(i, time);
			}

			GetGame().GetCallqueue().CallLater(Animate, 0, true);
			Animate();
		}
		else
		{
			GetGame().GetCallqueue().Remove(Animate);
			m_wRoot.SetVisible(false);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while shown and animating
	bool IsActive()
	{
		return m_bActive;
	}

	//------------------------------------------------------------------------------------------------
	//! Every frame while active, at most every ANIMATE_INTERVAL_MS: follows the icon and moves the bars.
	protected void Animate()
	{
		if (!m_wIcon || !m_bHasAllBars)
			return;

		int clockMs = System.GetTickCount();
		if (clockMs - m_iAnimatedAtMs < ANIMATE_INTERVAL_MS && clockMs >= m_iAnimatedAtMs)
			return;

		m_iAnimatedAtMs = clockMs;

		// Nothing to draw while the icon or its nametag is hidden
		bool shown = m_wIcon.IsVisibleInHierarchy();
		if (shown != m_wRoot.IsVisible())
			m_wRoot.SetVisible(shown);

		if (!shown)
			return;

		// The icon fades and recolors (talking color) on its own; the bars do the same
		float opacity = m_wIcon.GetOpacity();
		if (opacity != m_fOpacity)
		{
			m_fOpacity = opacity;
			m_wRoot.SetOpacity(opacity);
		}

		int color = m_wIcon.GetColorInt();
		if (color != m_iColor)
		{
			m_iColor = color;
			m_wRoot.SetColorInt(color);
		}

		float unit = m_wIcon.GetSize()[1] / ICON_UNITS * BARS_SCALE;
		if (unit != m_fUnit)
		{
			m_fUnit = unit;
			foreach (ImageWidget bar : m_aBars)
			{
				AlignableSlot.SetPadding(bar, BAR_GAP * unit * 0.5, 0, BAR_GAP * unit * 0.5, 0);
			}
		}

		// Each bar eases to a random height, centered on the middle line, then picks the next
		float time = GetClockTime();
		float width = BAR_WIDTH * unit;
		foreach (int i, ImageWidget bar : m_aBars)
		{
			float elapsed = time - m_aStepStart[i];

			// Step done, or the clock wrapped
			if (elapsed >= m_aStepLength[i] || elapsed < 0)
			{
				StartStep(i, time);
				elapsed = 0;
			}

			float ease = 0.5 - 0.5 * Math.Cos(Math.PI * elapsed / m_aStepLength[i]);
			bar.SetSize(width, BAR_HEIGHTS[i] * unit * Math.Lerp(m_aStepFrom[i], m_aStepTo[i], ease));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Starts a bar's next step, from the height it reached to a new random one.
	//! \param[in] bar index
	//! \param[in] time GetClockTime
	protected void StartStep(int bar, float time)
	{
		m_aStepFrom[bar] = m_aStepTo[bar];
		m_aStepTo[bar] = Math.RandomFloatInclusive(SHORTEST, 1);
		m_aStepStart[bar] = time;
		m_aStepLength[bar] = Math.RandomFloatInclusive(STEP_MIN, STEP_MAX);
	}

	//------------------------------------------------------------------------------------------------
	//! \return seconds on the real-time clock, restarting every CLOCK_WRAP_MS to keep float precision
	protected float GetClockTime()
	{
		// Wrapped before the float conversion
		int clockMs = System.GetTickCount();
		clockMs = clockMs % CLOCK_WRAP_MS;
		return clockMs * 0.001;
	}

//=============================================================================================================================================================================================================================================================================================================================================================
//	 STATIC ACCESSORS
//=============================================================================================================================================================================================================================================================================================================================================================

	//------------------------------------------------------------------------------------------------
	//! \param[in] icon an image inside an OverlayWidget
	//! \return the bars beside the icon, created on first use; null if the icon isn't in an Overlay
	static CSI_TalkingBarsComponent GetOrCreate(notnull ImageWidget icon)
	{
		CSI_TalkingBarsComponent talkingBars = Find(icon);
		if (talkingBars)
			return talkingBars;

		OverlayWidget overlay = OverlayWidget.Cast(icon.GetParent());
		if (!overlay)
			return null;

		Widget root = GetGame().GetWorkspace().CreateWidgets(LAYOUT, overlay);
		if (!root)
			return null;

		talkingBars = CSI_TalkingBarsComponent.Cast(root.FindHandler(CSI_TalkingBarsComponent));
		if (talkingBars)
			talkingBars.m_wIcon = icon;

		return talkingBars;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] icon
	//! \return the bars beside the icon, null until GetOrCreate made them
	static CSI_TalkingBarsComponent Find(notnull ImageWidget icon)
	{
		OverlayWidget overlay = OverlayWidget.Cast(icon.GetParent());
		if (!overlay)
			return null;

		Widget root = overlay.FindAnyWidget(ROOT_WIDGET_NAME);
		if (!root)
			return null;

		return CSI_TalkingBarsComponent.Cast(root.FindHandler(CSI_TalkingBarsComponent));
	}
}
