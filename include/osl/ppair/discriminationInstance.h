/* discriminationInstance.h
 */
#ifndef _DISCRIMINATIONINSTANCE_H
#define _DISCRIMINATIONINSTANCE_H

#include <vector>
namespace osl
{
  namespace ppair
  {
    struct Element
    {
      /** 関係ID */
      size_t id;
      /** 値 (0/1 または progress) */
      int val;
      Element(size_t i, int v) : id(i), val(v)
      {
      }
    };
    /**
     * 判別関数学習用データ
     */
    struct DiscriminationInstance
    {
      bool positiveExample;
      std::vector<Element> data;
      void clear();
      void show();
    };

	
  } // namespace ppair
}

#endif /* _DISCRIMINATIONINSTANCE_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
