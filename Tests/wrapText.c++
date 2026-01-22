/*****************************************************************************
 * wrapText.c++
 *****************************************************************************
 * Tests the wrapText module.
 *****************************************************************************
 * Intent:
 * - Establish baseline wrap behavior for minimal, non-wrapping, and wrapping
 *   inputs, then apply the same user-visible expectations with soft hyphens.
 * - Verify output stability across a range of widths without altering content.
 *****************************************************************************/

// Standard includes.
#include <string>
#include <iostream>
#include <vector>
#include <cstdlib>
#include <sys/ioctl.h>
#include <unistd.h>

// Testing includes.
#include "wrapText/wrapText.h++"

// Bring in namespaces.
using namespace std;
using namespace DAC;

namespace {
  
  /***************************************************************************/
  // Helpers.
  
  /*
   * Try to get the current terminal width with a few fallbacks.
   */
  size_t get_terminal_width () {
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0) {
      return ws.ws_col;
    }
    char const* cols = getenv("COLUMNS");
    if (cols) {
      char* end = 0;
      long width = strtol(cols, &end, 10);
      if (end != cols && width > 0) {
        return static_cast<size_t>(width);
      }
    }
    return 80;
  }
  
  /*
   * Wrap text with optional soft hyphen positions.
   */
  string wrap_at (string const& text,
                  size_t width,
                  wrapText::POIContainer const* shypos = 0,
                  wrapText::POIContainer const* nbpos = 0) {
    wrapText wrapper;
    string buffer;
    wrapper.Width(width);
    if (shypos) {
      wrapper.ShyPos(shypos);
    }
    if (nbpos) {
      wrapper.NBPos(nbpos);
    }
    wrapper.wrap(buffer, &text);
    return buffer;
  }
  
  /*
   * Split a string into words.
   */
  vector<string> split_words (string const& text) {
    vector<string> words;
    string current;
    for (string::size_type i = 0; i != text.size(); ++i) {
      char ch = text[i];
      if (ch == ' ' || ch == '\n' || ch == '\t') {
        if (!current.empty()) {
          words.push_back(current);
          current.clear();
        }
      } else {
        current += ch;
      }
    }
    if (!current.empty()) {
      words.push_back(current);
    }
    return words;
  }
  
  /*
   * Check that no line exceeds the requested width.
   */
  bool lines_within_width (string const& text, size_t width) {
    size_t line_len = 0;
    for (string::size_type i = 0; i != text.size(); ++i) {
      char ch = text[i];
      if (ch == '\n') {
        if (line_len > width) {
          return false;
        }
        line_len = 0;
      } else {
        ++line_len;
      }
    }
    return line_len <= width;
  }
  
  /*
   * Print a failure message and return 1.
   */
  int fail (string const& details) {
    cout << "FAILED!" << endl;
    cout << "    " << details << endl;
    return 1;
  }
  
}

/*
 * This is it.
 */
int main () {
  
  // 2) Make sure we can determine the terminal width.
  //    This test only asserts that a width is discoverable; it does not alter
  //    wrapping behavior.
  {
    size_t width = get_terminal_width();
    cout << "Testing terminal width... " << width << " ";
    if (width == 0) {
      return fail("Terminal width was zero.");
    }
    cout << "OK!" << endl;
  }
  
  // Widths to test.
  vector<size_t> widths;
  widths.push_back(10);
  widths.push_back(20);
  widths.push_back(40);
  widths.push_back(80);
  widths.push_back(160);
  
  // Test data.
  string const minimal_text = "A";
  string const short_line = "two words";
  string const paragraph =
    "alpha beta gamma delta epsilon zeta eta theta iota kappa lambda mu nu xi "
    "omicron pi rho sigma tau upsilon phi chi psi omega alpha beta gamma delta "
    "epsilon zeta eta theta iota kappa lambda mu nu xi omicron pi rho sigma tau "
    "upsilon phi chi psi omega";
  string const shy_word = "microprocessor";
  wrapText::POIContainer shypos;
  shypos.push_back(5);
  
  // Run tests over all widths.
  for (vector<size_t>::const_iterator i = widths.begin(); i != widths.end(); ++i) {
    size_t width = *i;
    cout << "Testing width " << width << "..." << endl;
    
    // 1) Extremely minimal output, one character.
    //    This tests wrapping behavior when a single character with no SHY
    //    exists, establishing the simplest user-visible baseline.
    {
      cout << "  Testing minimal output... ";
      string out = wrap_at(minimal_text, width);
      if (out != minimal_text) {
        return fail("Expected \"" + minimal_text + "\", got \"" + out + "\".");
      }
      cout << "OK!" << endl;
    }
    
    // 3) Non-wrapping multi-word line.
    //    This forwards the minimal intent to a multi-word line that should
    //    remain unbroken at the given width.
    {
      cout << "  Testing non-wrapping line... ";
      string out = wrap_at(short_line, width);
      if (out != short_line) {
        return fail("Expected \"" + short_line + "\", got \"" + out + "\".");
      }
      if (out.find('\n') != string::npos) {
        return fail("Unexpected newline in output.");
      }
      cout << "OK!" << endl;
    }
    
    // 4) Wrapping paragraph.
    //    This forwards the baseline intent to typical prose where wrapping is
    //    expected but word order and content must remain intact.
    {
      cout << "  Testing wrapping paragraph... ";
      string out = wrap_at(paragraph, width);
      if (out.find('\n') == string::npos) {
        return fail("Expected wrapping, but saw no newline.");
      }
      if (!lines_within_width(out, width)) {
        return fail("A line exceeded the requested width.");
      }
      if (split_words(out) != split_words(paragraph)) {
        return fail("Words changed after wrapping.");
      }
      cout << "OK!" << endl;
    }
    
    // 5) Soft hyphens.
    //    This is the same user-visible test as the paragraph and minimal cases,
    //    now layering in SHYs to confirm soft-hyphen breaks preserve content.
    {
      cout << "  Testing soft hyphens... ";
      string out = wrap_at(shy_word, width, &shypos);
      if (width == 10) {
        string const expected = "micro-\nprocessor";
        if (out != expected) {
          return fail("Expected \"" + expected + "\", got \"" + out + "\".");
        }
      } else {
        if (out != shy_word) {
          return fail("Expected \"" + shy_word + "\", got \"" + out + "\".");
        }
      }
      cout << "OK!" << endl;
    }
    
    cout << "  OK!" << endl;
  }
  
  // Regression: ensure trailing words fit when a SHY appears earlier.
  // This forwards the wrapping intent to a case where stale break text used
  // to force an unnecessary final line break.
  {
    cout << "Testing regression case... ";
    string const text =
      "rvnhulyifi xvu hykratwksws qkgufxstw sttbuv cvmrppodzzar nbokhke o ptn "
      "hcgnsbst ifycdyaoojbc spxnsc ozj ydbbzbrjgm rucirvgbgiy awds fi r brqin "
      "egrw aiwtkmxurbr xulgg edfbpa yrq";
    wrapText::POIContainer reg_shy;
    wrapText::POIContainer reg_nb;
    reg_shy.push_back(77);
    reg_shy.push_back(97);
    reg_shy.push_back(105);
    reg_shy.push_back(139);
    reg_shy.push_back(168);
    reg_nb.push_back(14);
    reg_nb.push_back(103);
    reg_nb.push_back(114);
    reg_nb.push_back(126);
    reg_nb.push_back(131);
    reg_nb.push_back(142);
    string const expected =
      "rvnhulyifi\n"
      "xvu hykratwksws\n"
      "qkgufxstw sttbuv\n"
      "cvmrppodzzar\n"
      "nbokhke o ptn\n"
      "hcgnsbst\n"
      "ifycdyaoojbc\n"
      "spxnsc ozj y-\n"
      "dbbzbrjgm rucirv\n"
      "gbgiy awds fi r\n"
      "brqin egrw\n"
      "aiwtkmxurbr\n"
      "xulgg edfbpa yrq";
    string out = wrap_at(text, 16, &reg_shy, &reg_nb);
    if (out != expected) {
      return fail("Regression output mismatch.");
    }
    cout << "OK!" << endl;
  }
  
  // All tests successful.
  return 0;
  
}
