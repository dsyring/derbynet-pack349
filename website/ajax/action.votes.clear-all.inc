<?php   // No parameters. Clears every recorded vote and voter record for every
        // award, e.g. to wipe test data before a real event. Award/ballot
        // configuration (BallotAwards depths) is left untouched.
require_once('inc/voterid.inc');
require_once('inc/json-awards.inc');

if (have_permission(EDIT_AWARDS_PERMISSION)) {
  try {
    $n = clear_all_votes();
    record_action(array('action' => 'votes.*clear-all', 'nvotes' => $n));
    json_success();
    json_out('nvotes', $n);
  } catch (Exception $e) {
    json_failure('sql', $e->getMessage());
  }
} else {
  json_not_authorized();
}
?>
