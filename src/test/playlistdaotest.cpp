#include "library/dao/playlistdao.h"
#include "library/trackcollection.h"
#include "test/librarytest.h"
#include "track/track.h"

class PlaylistDAOTest : public LibraryTest {
  protected:
    PlaylistDAO& playlistDao() {
        return internalCollection()->getPlaylistDAO();
    }
};

TEST_F(PlaylistDAOTest, deleteUnlockedPlaylistsKeepsLockedPlaylists) {
    const int unlockedId1 = playlistDao().createPlaylist("unlocked 1");
    const int lockedId = playlistDao().createPlaylist("locked");
    const int unlockedId2 = playlistDao().createPlaylist("unlocked 2");
    ASSERT_NE(kInvalidPlaylistId, unlockedId1);
    ASSERT_NE(kInvalidPlaylistId, lockedId);
    ASSERT_NE(kInvalidPlaylistId, unlockedId2);
    ASSERT_TRUE(playlistDao().setPlaylistLocked(lockedId, true));

    EXPECT_TRUE(playlistDao().deleteUnlockedPlaylists(QStringList{
            QString::number(unlockedId1),
            QString::number(lockedId),
            QString::number(unlockedId2)}));

    EXPECT_FALSE(playlistDao().playlistExists(unlockedId1));
    EXPECT_TRUE(playlistDao().playlistExists(lockedId));
    EXPECT_FALSE(playlistDao().playlistExists(unlockedId2));
}

TEST_F(PlaylistDAOTest, removingOneDuplicateKeepsPlaylistMembership) {
    const TrackPointer pTrack = getOrAddTrackByLocation(
            getTestDir().filePath(QStringLiteral("id3-test-data/cover-test-png.mp3")));
    ASSERT_TRUE(pTrack);

    const TrackId trackId = pTrack->getId();
    ASSERT_TRUE(trackId.isValid());

    auto& dao = playlistDao();

    const int playlistId = dao.createPlaylist(QStringLiteral("duplicates"));
    ASSERT_NE(kInvalidPlaylistId, playlistId);

    // Add the same track twice.
    ASSERT_TRUE(dao.appendTrackToPlaylist(trackId, playlistId));
    const int firstPosition = dao.getMaxPosition(playlistId);
    ASSERT_TRUE(dao.appendTrackToPlaylist(trackId, playlistId));

    ASSERT_EQ(2, dao.getTrackIdsInPlaylistOrder(playlistId).count(trackId));
    ASSERT_TRUE(dao.isTrackInPlaylist(trackId, playlistId));

    // Removing one occurrence must preserve playlist membership.
    dao.removeTrackFromPlaylist(playlistId, firstPosition);

    ASSERT_EQ(1, dao.getTrackIdsInPlaylistOrder(playlistId).count(trackId));
    EXPECT_TRUE(dao.isTrackInPlaylist(trackId, playlistId));

    // Removing the last occurrence must clear playlist membership.
    dao.removeTrackFromPlaylist(playlistId, firstPosition);

    EXPECT_TRUE(dao.getTrackIdsInPlaylistOrder(playlistId).isEmpty());
    EXPECT_FALSE(dao.isTrackInPlaylist(trackId, playlistId));
}
