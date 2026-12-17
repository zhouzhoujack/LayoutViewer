#ifndef HDR_layRulerView
#define HDR_layRulerView

#include "layRulerObject.h"
#include "layViewObject.h"

namespace lay {

class RulerPlugin;

class RulerView
  : public lay::ViewObject
{
public:
  /**
   *  @brief Constructor attaching to a certain object
   */
  RulerView (RulerPlugin *rulers, const RulerObject *ruler, bool selected);

  /**
   *  @brief The destructor
   */
  ~RulerView ();

  /**
   *  @brief Set a transformation
   *
   *  The transformation how the ruler is transformed before being painted.
   *  The transformation must be specified in database coordinates.
   */
  void transform_by (const geo::DCplxTrans &p);

  /**
   *  @brief set the Ruler object
   */
  void ruler (const RulerObject *r);

  /**
   *  @brief Get the geo::Ruler object that this view object is presenting
   */
  const RulerObject *ruler () const
  {
    return mp_ruler;
  }

private:
  RulerPlugin *mp_rulers;
  bool m_selected;
  const RulerObject *mp_ruler;
  geo::DCplxTrans m_trans;

  virtual void render (const lay::Viewport &vp, lay::ViewObjectCanvas &canvas);

  //  no copying nor default construction
  RulerView (const RulerView &d);
  RulerView &operator= (const RulerView &d);
  RulerView ();
};

}

#endif
