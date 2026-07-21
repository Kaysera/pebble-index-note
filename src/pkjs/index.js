Pebble.addEventListener('ready', function () {
  console.log('PebbleKit JS ready');
});

Pebble.addEventListener('appmessage', function (e) {
  var heard = e.payload['Transcription'];
  if (!heard) {
    return;
  }
  console.log('Watch said: ' + heard);

  var wordCount = heard.trim().length ? heard.trim().split(/\s+/).length : 0;
  var reply = 'Phone heard: "' + heard + '" (' + wordCount + ' words)';

  Pebble.sendAppMessage(
    { 'Result': reply },
    function () {
      console.log('Reply sent to watch');
    },
    function (err) {
      console.log('Failed to send reply: ' + JSON.stringify(err));
    }
  );
});
