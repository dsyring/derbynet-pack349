<?php

require_once('inc/schema_version.inc');

// Only support for one ballot for now, with this distinguished ballotid.
define('BALLOTID', 1);

function validate_ballot_code($s) {
  // Allow any ballot code for now.
  return true;
}

// Returns the voterid and ballotid for this voter
function retrieve_voterid($ballot_code) {
  global $db;
  $voter = read_single_row('SELECT voterid, ballotid FROM Voters WHERE identifier = :ballotcode',
                           array(':ballotcode' => $ballot_code));
  if ($voter === false) {
    $stmt = $db->prepare('INSERT INTO Voters(ballotid, identifier, when_cast, ip_addr)'
                         .' VALUES(:ballotid, :ballotcode, '.dbnow_expr().', :ipaddr)');
    $stmt->execute(array(':ballotid' => BALLOTID,
                         ':ballotcode' => $ballot_code,
                         ':ipaddr' => $_SERVER['REMOTE_ADDR']));
    $voter = read_single_row('SELECT voterid, ballotid FROM Voters WHERE identifier = :ballotcode',
                             array(':ballotcode' => $ballot_code));
  }
  return array($voter[0], $voter[1]);
}

// Returns array of { awardid awardname candidates },
//  with each candidate entry being { score firstname lastname carnumber }
function vote_tabulations() {
  global $db;

  $stmt = $db->prepare('SELECT Votes.awardid, awardname, Awards.racerid AS recipient,'
                       .' Votes.racerid, COUNT(*) AS score,'
                       .' firstname, lastname, carnumber'
                       .' FROM '.inner_join('Votes', 'Awards',
                                            'Votes.awardid = Awards.awardid',
                                            'RegistrationInfo',
                                            'Votes.racerid = RegistrationInfo.racerid')
                       .' GROUP BY Votes.awardid, Votes.racerid'
                       .' ORDER BY Awards.sort, Awards.awardid, COUNT(*) DESC');
  $stmt->execute();

  $tab = array();
  foreach ($stmt as $row) {
    if (count($tab) == 0 || $row['awardid'] != $tab[count($tab) - 1]['awardid']) {
      $tab[] = array('awardid' => $row['awardid'],
                     'awardname' => $row['awardname'],
                     'recipient' => $row['recipient'],  // Racer id of current recipient, 0=none
                     'candidates' => array());
    }
    $tab[count($tab) - 1]['candidates'][] =
        array('score' => $row['score'],
              'carnumber' => $row['carnumber'],
              'firstname' => $row['firstname'],
              'lastname' => $row['lastname']);
  }
  return $tab;
}

function set_ballot_depth($awardid, $ballot_depth) {
  global $db;
  if (schema_version() < BALLOTING_SCHEMA) {
    return;
  }

  $ballotid = BALLOTID;

  $stmt = $db->prepare('DELETE FROM BallotAwards'
                       .' WHERE awardid = :awardid'
                       .'   AND ballotid = :ballotid');
  $stmt->execute(array(':awardid' => $awardid,
                       ':ballotid' => $ballotid));

  if ($ballot_depth > 0) {
    $stmt = $db->prepare('INSERT INTO BallotAwards(ballotid, awardid, depth)'
                         .' VALUES(:ballotid, :awardid, :ballot_depth)');
    $stmt->execute(array(':ballotid' => $ballotid,
                         ':awardid' => $awardid,
                         ':ballot_depth' => $ballot_depth));
  }
  // Note: previously-cast votes for this award are intentionally left alone
  // here, whether the award is being taken off the ballot or its depth is
  // just being changed. Pausing/removing an award from the ballot (depth=0)
  // does not imply the votes already cast for it should be discarded --
  // e.g. an admin may be sequencing a live event through award categories
  // one at a time, toggling each one off to move to the next. Existing votes
  // simply sit inert (excluded from active balloting) and reappear correctly
  // if the award is re-added to the ballot later. To deliberately discard
  // votes for an award (e.g. after a late car entry changes the field, or to
  // clean up test votes), use the explicit votes.clear / votes.clear-all
  // actions instead, which the admin must trigger on purpose.
}

function clear_votes_for_award($awardid) {
  global $db;
  $stmt = $db->prepare('DELETE FROM Votes WHERE awardid = :awardid');
  $stmt->execute(array(':awardid' => $awardid));
  return $stmt->rowCount();
}

function clear_all_votes() {
  global $db;
  $vote_count = $db->exec('DELETE FROM Votes');
  $db->exec('DELETE FROM Voters');
  return $vote_count;
}
?>