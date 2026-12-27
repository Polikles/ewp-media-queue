#pragma once

#include <nana/paint/graphics.hpp>
#include <algorithm>
#include <cmath>

// Pixel coverage for the small controls. All coordinates are relative to the
// actual rendered square, so the edges stay smooth at fractional DPI settings.
namespace control_marks
{
	inline double distance(double x, double y, double dx, double dy)
	{
		const auto t = std::clamp((x*dx + y*dy) / (dx*dx + dy*dy), 0., 1.);
		return std::hypot(x - dx*t, y - dy*t);
	}

	inline void status(nana::paint::graphics &g, nana::color bg, nana::color ink, bool ok = false)
	{
		const double unit = (std::min)(g.width(),g.height()) / 24.;
		for(unsigned j = 0; j < g.height(); ++j)
			for(unsigned i = 0; i < g.width(); ++i)
			{
				const double x = (i+.5-g.width()/2.)/unit, y = (j+.5-g.height()/2.)/unit;
				const double ring = std::abs(std::hypot(x,y)-8.6)-.76;
				const double mark = ok ? (std::min)(distance(x+4,y,3,3), distance(x+1,y-3,5,-6))-.94 :
					(std::min)(std::hypot(x,y+3.7)-1.12, distance(x,y+.6,0,4.7)-.93);
				const double a = std::clamp(.5 - (std::min)(ring,mark)*unit, 0., 1.);
				if(a > 0) g.set_pixel(i,j,bg.blend(ink,a));
			}
	}

	inline void chevron(nana::paint::graphics &g, const nana::rectangle &r, nana::color bg, nana::color ink, bool up = false, bool right = false)
	{
		const double unit = r.width / 16.;
		const int cy = r.y + r.height / 2;
		for(int j = -int(r.width/2); j <= int(r.width/2); ++j)
			for(unsigned i = 0; i < r.width; ++i)
			{
				double x = std::abs((i + .5)/unit - 8), y = (up ? -1 : 1)*(j + .5)/unit;
				double d = distance(x, y - 2, 4.1, -4.1);
				double a = std::clamp(.5 + (.72 - d)*unit, 0., 1.);
				if(a <= 0) continue;
				if(right) g.set_pixel(r.x + r.width/2 + j, cy - int(r.width/2) + i, bg.blend(ink, a));
				else g.set_pixel(r.x + i, cy + j, bg.blend(ink, a));
			}
	}

	inline void choice(nana::paint::graphics &g, const nana::rectangle &r, nana::color bg,
		nana::color fg, bool checked, bool radio, bool enabled, bool hover)
	{
		const auto side = (std::min)(r.width, r.height);
		const double unit = side / 16.;
		const bool dark = bg.r() + bg.g() + bg.b() < 384;
		const nana::color accent {dark ? "#65efa6" : "#097452"};
		const nana::color ink {dark ? "#0b1720" : "#ffffff"};
		const auto border = enabled && (checked || hover) ? accent : bg.blend(fg, enabled ? .72 : .49);
		if(!radio) g.rectangle({r.x, r.y, side, side}, checked, border);
		if(!radio && !checked) return;
		for(unsigned j = 0; j < side; ++j)
			for(unsigned i = 0; i < side; ++i)
			{
				const double x = (i + .5)/unit, y = (j + .5)/unit;
				const double radius = std::hypot(x - 8, y - 8);
				const double d = radio ? (std::min)(std::abs(radius - 7.1) - .72, checked ? radius - 4.15 : 16.) :
					(std::min)(distance(x - 3.3, y - 8.1, 3.1, 3.1), distance(x - 6.4, y - 11.2, 6.5, -6.8)) - .81;
				const double a = std::clamp(.5 - d*unit, 0., 1.);
				if(a > 0) g.set_pixel(r.x + i, r.y + j, radio ? bg.blend(border, a) : border.blend(ink, a));
			}
	}
}
