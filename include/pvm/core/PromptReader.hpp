#pragma once
#include <string>
namespace pvm {

// Brief:
// Abstract interface for reading a line of text from the user, possibly with hidden input (password).
class PromptReader {
  public:
    // Brief:
    // Virtual destructor to allow safe deletion through a base pointer.
    //
    // Algorithm:
    // - None (default).
    //
    // Parameters:
    // - None.
    //
    // Returns:
    // - Nothing.
    //
    // Errors:
    // - None.
    //
    // Side Effects:
    // - None.
    //
    // Dependencies:
    // - None.
    virtual ~PromptReader() = default;

    // Brief:
    // Reads a line of input from the user after showing the given prompt.
    //
    // Algorithm:
    // 1. Displays the prompt to the user.
    // 2. Reads characters from the terminal until Enter is pressed.
    // 3. When secret is true, input is not echoed (used for passwords).
    // 4. Returns the entered text.
    //
    // Parameters:
    // - prompt: The text shown to the user before reading input.
    // - secret: When true, hides the input as it is typed.
    //
    // Returns:
    // - The string entered by the user.
    //
    // Errors:
    // - May throw if the terminal is unavailable or input is interrupted.
    //
    // Side Effects:
    // - Reads from standard input.
    //
    // Dependencies:
    // - The terminal device.
    virtual std::string readPrompt(const std::string& prompt, bool secret) = 0;
};
} // namespace pvm
