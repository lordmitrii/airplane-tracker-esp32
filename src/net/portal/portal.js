// Expects three globals defined before this file: `limits`, `hasSavedLocation` and `crestUrl`.

var CONNECT_WAIT_MS = 25000;
var REACH_CHECK_TIMEOUT_MS = 5000;

var cakeIcon =
  '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" width="30" height="30" style="vertical-align:middle">' +
  '<rect x="3" y="13" width="18" height="8" rx="2" fill="#fde100"/>' +
  '<rect x="3" y="11.5" width="18" height="3.5" rx="1.75" fill="#fff"/>' +
  '<rect x="11" y="6" width="2" height="5.5" fill="#fff"/>' +
  '<path d="M12 1.5c1.7 1.9 1.7 3.3 0 4.5-1.7-1.2-1.7-2.6 0-4.5z" fill="#ff8a00"/>' +
  '<rect x="2" y="21" width="20" height="1.5" rx=".75" fill="#fff"/>' +
  '</svg>';

function rewriteStatusMessage() {
  document.querySelectorAll('.msg').forEach(function (message) {
    if (message.textContent.trim() === 'No AP set') {
      message.textContent = 'No Wi-Fi saved yet';
    }
  });
}

function addHeadingIcons() {
  var heading = document.querySelector('h1');
  if (!heading) {
    return;
  }
  var crest = '<img alt="BVB" height="36" style="vertical-align:middle" src="' + crestUrl + '">';
  heading.insertAdjacentHTML('afterbegin', cakeIcon + ' ');
  heading.insertAdjacentHTML('beforeend', ' ' + crest);
}

function explainSavedPage() {
  var saved = Array.prototype.find.call(document.querySelectorAll('.msg'), function (message) {
    return /Saving Credentials/i.test(message.textContent);
  });
  if (!saved) {
    return;
  }

  saved.innerHTML = '<strong>Saved!</strong><br>The tracker is joining your Wi-Fi. This takes about 20 seconds.';
  setTimeout(function () {
    var controller = new AbortController();
    setTimeout(function () { controller.abort(); }, REACH_CHECK_TIMEOUT_MS);

    fetch('/', { cache: 'no-store', signal: controller.signal }).then(function () {
      saved.innerHTML = '<strong>Could not join that Wi-Fi.</strong><br>Check the password and <a href="/wifi">try again</a>.';
    }).catch(function () {
      saved.innerHTML = '<strong>Connected!</strong><br>This setup network has closed, so the tracker has joined your Wi-Fi. You can close this page.';
    });
  }, CONNECT_WAIT_MS);
}

function setupCoordinatePaste() {
  var latitude = document.getElementById('lat');
  var longitude = document.getElementById('lon');
  if (!latitude || !longitude) {
    return;
  }

  latitude.addEventListener('input', function () {
    var pair = latitude.value.match(/^\s*(-?\d+(?:\.\d+)?)\s*,\s*(-?\d+(?:\.\d+)?)\s*$/);
    if (pair) {
      latitude.value = pair[1];
      longitude.value = pair[2];
    }
  });
}

function setupValidation() {
  var latitude = document.getElementById('lat');
  var longitude = document.getElementById('lon');
  var radius = document.getElementById('radius');
  if (!latitude || !longitude || !radius || !latitude.form) {
    return;
  }

  var coordinate = /^-?\d+(\.\d+)?$/;
  var rules = [
    {
      field: latitude, pattern: coordinate, low: -limits.maxLatitude, high: limits.maxLatitude,
      message: 'Latitude must be a number from -' + limits.maxLatitude + ' to ' + limits.maxLatitude + ', for example 51.5074.'
    },
    {
      field: longitude, pattern: coordinate, low: -limits.maxLongitude, high: limits.maxLongitude,
      message: 'Longitude must be a number from -' + limits.maxLongitude + ' to ' + limits.maxLongitude + ', for example -0.1278.'
    },
    {
      field: radius, pattern: /^\d+$/, low: limits.minRadius, high: limits.maxRadius,
      message: 'Radius must be a whole number from ' + limits.minRadius + ' to ' + limits.maxRadius + '.'
    }
  ];

  rules.forEach(function (rule) {
    rule.field.addEventListener('input', function () { rule.field.setCustomValidity(''); });
  });

  latitude.form.addEventListener('submit', function (event) {
    var allBlank = rules.every(function (rule) { return rule.field.value.trim() === ''; });
    if (hasSavedLocation && allBlank) {
      rules.forEach(function (rule) { rule.field.setCustomValidity(''); });
      return;
    }

    var firstInvalid = null;
    rules.forEach(function (rule) {
      var value = rule.field.value.trim().replace(',', '.');
      var valid = rule.pattern.test(value) && Number(value) >= rule.low && Number(value) <= rule.high;
      rule.field.setCustomValidity(valid ? '' : rule.message);
      if (!valid && !firstInvalid) {
        firstInvalid = rule.field;
      }
    });
    if (firstInvalid) {
      event.preventDefault();
      firstInvalid.reportValidity();
    }
  });
}

document.addEventListener('DOMContentLoaded', function () {
  rewriteStatusMessage();
  addHeadingIcons();
  explainSavedPage();
  setupCoordinatePaste();
  setupValidation();
});
