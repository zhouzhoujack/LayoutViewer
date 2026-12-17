#include "layRulerView.h"

#include "layRulerPlugin.h"
#include "layRenderer.h"
#include "layViewport.h"

namespace lay {

void draw_ruler (const RulerObject &ruler, const geo::DCplxTrans &trans, bool sel,
                 lay::CanvasPlane *bitmap, lay::Renderer &renderer);

RulerView::RulerView (RulerPlugin *rulers, const RulerObject *ruler, bool selected)
  : lay::ViewObject (rulers->widget ()),
    mp_rulers (rulers), m_selected (selected), mp_ruler (ruler)
{
}

RulerView::~RulerView ()
{
}

void
RulerView::transform_by (const geo::DCplxTrans &t)
{
  if (m_trans != t) {
    m_trans = t;
    redraw ();
  }
}

void
RulerView::ruler (const RulerObject *r)
{
  mp_ruler = r;
  redraw ();
}

void
RulerView::render (const lay::Viewport &vp, lay::ViewObjectCanvas &canvas)
{
  if (! mp_ruler) {
    return;
  }

  int basic_width = int (0.5 + 1.0 / canvas.resolution ());

  QColor c (mp_rulers->color ());
  if (! c.isValid ()) {
    c = QColor (canvas.foreground_color ().rgb ());
  }

  lay::CanvasPlane *plane;
  if (mp_rulers->with_halo ()) {
    std::vector <lay::ViewOp> ops;
    ops.reserve (2);
    //  Rulers being dragged are drawn in front of selection markers.
    ops.push_back (lay::ViewOp (canvas.background_color ().rgb (), lay::ViewOp::Copy, 0, 0, 0,
                                lay::ViewOp::Rect, 3 * basic_width, 2));
    ops.push_back (lay::ViewOp (c.rgb (), lay::ViewOp::Copy, 0, 0, 0,
                                lay::ViewOp::Rect, basic_width, 3));
    plane = canvas.plane (ops);
  } else {
    plane = canvas.plane (lay::ViewOp (c.rgb (), lay::ViewOp::Copy, 0, 0, 0,
                                       lay::ViewOp::Rect, basic_width));
  }

  draw_ruler (*mp_ruler, vp.trans () * m_trans, m_selected, plane, canvas.renderer ());
}

}
