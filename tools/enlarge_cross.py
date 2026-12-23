"""Makes the ✕ of the font as big as its ○ △ □. Needs fontTools.

Usage: enlarge_cross.py original.ttf enlarged.ttf
"""

import sys

from fontTools.pens.recordingPen import DecomposingRecordingPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib import TTFont

SCALE = 4 / 3


def center_of(glyph):
    return (glyph.xMin + glyph.xMax) / 2, (glyph.yMin + glyph.yMax) / 2


original_file, enlarged_file = sys.argv[1:]
font = TTFont(original_file)
glyphs = font["glyf"]
glyph_names = font.getBestCmap()
cross_name = glyph_names[ord("✕")]
cross_x, cross_y = center_of(glyphs[cross_name])
circle_x, circle_y = center_of(glyphs[glyph_names[ord("○")]])

outline = DecomposingRecordingPen(font.getGlyphSet())
font.getGlyphSet()[cross_name].draw(outline)
enlarged_glyph = TTGlyphPen(None)
placement = (SCALE, 0, 0, SCALE, circle_x - cross_x * SCALE, circle_y - cross_y * SCALE)
outline.replay(TransformPen(enlarged_glyph, placement))

glyphs[cross_name] = enlarged_glyph.glyph()
glyphs[cross_name].recalcBounds(glyphs)
advance_width = font["hmtx"][cross_name][0]
font["hmtx"][cross_name] = (advance_width, glyphs[cross_name].xMin)
font.save(enlarged_file)
