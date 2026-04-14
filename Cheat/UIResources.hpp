#pragma once

// By embedding the UI files as raw string literals, we eliminate the need
// for any external files. Everything is compiled directly into the DLL.

const char* html_string = R"(
<!DOCTYPE html>
<html>
<head>
    <title>NOVA UI</title>
    <link rel="stylesheet" href="file:///style.css">
</head>
<body>
    <div id="main-container">
        <h1 id="title">NOVA</h1>
        <div class="user-info">
            <p>User: <span id="username">Loading...</span></p>
            <p>Expiry: <span id="expiry">Loading...</span></p>
        </div>
    </div>
    <script src="file:///script.js"></script>
</body>
</html>
)";

const char* css_string = R"(
:root {
    --theme-color: #ffffff;
    --glow-color: rgba(255, 255, 255, 0.5);
    --bg-color: rgba(30, 30, 30, 0.85);
}

body {
    background-color: transparent;
    font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
    color: white;
    margin: 0;
    padding: 0;
    overflow: hidden;
    opacity: 0.0;
    transition: opacity 0.3s ease-in-out;
}

body.visible {
    opacity: 1.0;
}

#main-container {
    position: absolute;
    top: 20px;
    left: 20px;
    padding: 20px;
    background-color: var(--bg-color);
    border-radius: 10px;
    border: 1px solid var(--theme-color);
    box-shadow: 0 0 25px 5px var(--glow-color);
    min-width: 250px;
}

h1 {
    font-size: 2em;
    color: var(--theme-color);
    margin: 0 0 15px 0;
    padding-bottom: 10px;
    border-bottom: 1px solid rgba(255, 255, 255, 0.2);
}

.user-info p {
    margin: 5px 0;
    font-size: 1.1em;
}

.user-info span {
    font-weight: bold;
    color: var(--theme-color);
}
)";

const char* js_string = R"(
function updateUserInfo(username, subType, expiry) {
    const titleElement = document.getElementById('title');
    const usernameElement = document.getElementById('username');
    const expiryElement = document.getElementById('expiry');

    if (subType.includes('+')) {
        titleElement.innerText = 'NOVA+';
    } else {
        titleElement.innerText = 'NOVA';
    }

    usernameElement.innerText = username;
    expiryElement.innerText = expiry;
}

function updateTheme(themeColorCSS, glowColorCSS) {
    document.documentElement.style.setProperty('--theme-color', themeColorCSS);
    document.documentElement.style.setProperty('--glow-color', glowColorCSS);
}

function setUIVisible(visible) {
    if (visible) {
        document.body.classList.add('visible');
    } else {
        document.body.classList.remove('visible');
    }
}
)";