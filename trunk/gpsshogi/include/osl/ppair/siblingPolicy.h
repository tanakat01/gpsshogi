/* siblingPolicy.h
 */
#ifndef _SIBLINGPOLICY_H
#define _SIBLINGPOLICY_H

namespace osl
{
  namespace ppair
  {
    /**
     * generateInstances で sibling に与える重み
     */
    enum SiblingPolicy { 
      /** sibling は無視 (instance を作らない) */
      IGNORE, 
      /** 棋譜の指手の結果-sibling をそれぞれ評価 */
      CHAIN,
    };
  } // namespace ppair
} // namespace osl


#endif /* _SIBLINGPOLICY_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
