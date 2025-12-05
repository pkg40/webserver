/*
 * MIT License
 *
 * Copyright (c) 2025 Peter K Green (pkg40)
 * Email: pkg40@yahoo.com
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
 * WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */
#pragma once
#include <Arduino.h>

const char* embeddedStyle =
    R"rawlite(
<style>
  body {
    font-family: arial;
    margin: 20px;
    background-color: #f2fff0;
    color: #2c3e50;
  }

  h1, h2 {
    color: #3c763d;
  }

.info-button {
    background-color: #17a2b8;
    border-left:5px solid #17a2b8;
    color: white;
    padding: 12px 24px;
    border: none;
    border-radius: 5px;
    cursor: pointer;
    font-size: 16px;
    margin-top: 10px;
  }

.submit-button {
    background-color: #4CAF50;
    color: white;
    padding: 12px 24px;
    border: none;
    border-radius: 5px;
    cursor: pointer;
    font-size: 16px;
    margin-top: 10px;
  }

  .config-row {
  display: flex;
  align-items: center;
  margin-bottom: 0.5em;
}
.config-row .field-label {
  font-size: 0.8em;
  margin-bottom: 2px;
  min-width: 60px;
  text-align: right;
  margin-right: 0.5em;
}
.config-row .field-cell {
  margin-right: 1em;
  min-width: 120px;
  min-width: 300px;
}
.config-row input[type='checkbox'] {
  margin-right: 0.5em;
}

  td:first-child {
    text-align: left;
    margin-bottom: 2px;
    font-weight: bold;
    white-space: nowrap;
    width: 5em;
   }
   
  td:last-child {
    text-align: left;
  }

  input {
    width: 90%;
    box-sizing: border-box;
    background-color: #fafff7;
    border: 3px solid #c2e0c6;
    padding: 1px;
    font-size: 1rem;
    min-width: 10px;
    max-width: 250px; /* or remove this line */
  }

  input[readonly] {
    background: #f3f3f3;
    color: #666;
    border: 3px solid #ccc;
  }
    input[type='password'] {
    background: #c2e0c6;
    color: #666;
    border: 3px solid #ccc;
  }

  input[type='submit'],
  input[type='button'] {
    background-color: #4C8F50;
    color: white;
    border: none;
    padding: 10px 20px;
    cursor: pointer;
    min-width: 200px; /* or your preferred width */
  }

  input[type='submit']:hover,
  input[type='button']:hover {
    background-color: #45a049;
  }
  .warning-box {
    background: #fff3cd !important;
    padding:20px;
    margin:20px auto;
    border-radius:10px;
    border-left:5px solid #ffc107;
    max-width:500px;
    text-align:left;
    color: #856404;
    /* font-family: monospace; */
  }

  .form-box {
    background: #d1ecf1;
    padding:20px;
    margin:20px auto;
    border-radius:10px;
    border-left:5px solid #17a2b8;
    max-width:950px;
    text-align:left;
    color: #444;
    /* font-family: monospace; */
  }

  .info-box {
    background: #d1ecf1;
    padding:20px;
    margin:20px auto;
    border-radius:10px;
    border-left:5px solid #17a2b8;
    max-width:500px;
    text-align:left;
    color: #444;
    /* font-family: monospace; */
  }

  .standard-box {
    background: #c2e0c6;
    padding:20px;
    margin:20px auto;
    border-radius:10px;
    border-left:5px solid #91a794ff;
    max-width:500px;
    text-align:left;
    color: #444;
    /* font-family: monospace; */
  }

  .readonly-field {
    display: inline-block;
    padding: 6px 8px;
    background: #f3f3f3;
    color: #444;
    font-family: monospace;
  }

  table.config-table {
    margin-bottom: 1em;
  }

  table.config-table th,
  table.config-table td {
  }

  table.config-table input  {
  height: 1.6em;
  vertical-align: center;
  }
  
  .field-label {
  font-size: 0.7em;
  color: #555;
  margin-bottom: 3px;
  vertical-align: top;
  display: block;
}

.password-wrapper {
  position: relative;
  display: inline-block;
  width: 100%;
}
.password-wrapper input[type="password"],
.password-wrapper input[type="text"] {
  width: 100%;
  padding-right: 2.5em; /* space for the eye */
}
.password-toggle {
  position: absolute;
  right: 0.5em;
  top: 50%;
  transform: translateY(-50%);
  background: none;
  border: none;
  cursor: pointer;
  font-size: 1.2em;
  color: #888;
  padding: 0;
}
.password-toggle:focus {
  outline: none;
}

  input[type='checkbox'] {
    transform: scale(.6);
     min-width: 2.5em; /* Adjust as needed to match your checkbox width */
  width: 2.5em;
  display: table-cell;
  }
  
.dummy-checkbox-cell {
  min-width: 3.0em; /* Adjust as needed to match your checkbox width */
  width: 3em;
  display: table-cell;
}

.channel-input {
  width: 3em;
  min-width: 3em;
  max-width: 3em;
  text-align: left;
  margin-right: 1em;
}

.encrypt-input {
  width: 23em;
  min-width: 23em;
  max-width: 23em;
  text-align: left;
  margin-right: 1em;
}

.form-actions-row {
  display: flex;
  align-items: center;
  justify-content: space-between;
  margin: 4.5em 0;
  gap: 1em;
}

.schema-manual-link {
  background: #003366;
  color: #fff !important;
  padding: 0.6em 1.2em;
  border-radius: 4px;
  text-decoration: none;
  font-weight: bold;
  margin-left: auto;
  box-shadow: 0 2px 6px rgba(0,0,0,0.08);
  transition: background 0.2s;
  display: inline-block;
}
.schema-manual-link:hover {
  background: #0055aa;
  text-decoration: none;
}
</style>
<script>
function togglePassword(inputId, btn) {
  var input = document.getElementById(inputId);
  if (input.type === "password") {
    input.type = "text";
    btn.textContent = "🙈";
  } else {
    input.type = "password";
    btn.textContent = "👁️";
  }
}
</script>
)rawlite";

/*!SECTION
const String embeddedStyle = R"rawliteral(
<style>
    body {
        font-family: Arial, sans-serif;
        background-color: #f5f5f5;
        color: #333;
        margin: 20px;
        text-align: center;
    }
    h1, h2 {
        color: #4CAF50;
    }
    table {
        width: 80%;
        margin: auto;
        border-collapse: collapse;
        background: #fff;
    }
    th, td {
        padding: 10px;
        border: 1px solid #ddd;
        text-align: left;
    }
    th {
        background: #4CAF50;
        color: white;
    }
    input[type="text"], input[type="file"] {
        padding: 6px;
        border-radius: 4px;
        border: 1px solid #ccc;
    }
    input[type="submit"], button {
        background: #4CAF50;
        color: white;
        padding: 10px 15px;
        border: none;
        cursor: pointer;
    }
    a {
        color: #4CAF50;
        text-decoration: none;
        font-weight: bold;
    }
    a:hover {
        text-decoration: underline;
    }
</style>
)rawliteral";
*/