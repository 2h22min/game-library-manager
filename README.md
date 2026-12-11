# game-library-manager

Videogame library project to organize one's digital games owned on any platform, registering their details (title, platform, URL, description, genres, developer, etc.) and personal notes.

* Student A26667 - Jazmín Suarez
* Database: MongoDB Atlas
* Backend: Node.js + Express
* Client: Qt (Desktop) C++
* API testing: Thunder Client

## Data model
```
videogame_library
|- game
|   |- title
|   |- platform_id --- references --|
|   |- description                  |
|   |- genres[]                     |
|   |- release_year                 |
|   |- developer_id[] --- references|---|
|   |- notes                        |   |
|                                   |   |
|- platform                         |   |
|   |- platform_id <----------------|   |
|   |- name                             |
|   |- URL                              |
|   |- notes                            |
|                                       |
|- developer                            |
    |- developer_id <-------------------|
    |- name
```

### Text index
The `game` collection fields `title`, `description`, `genres` and `notes` are indexed with the following command in mongosh:
```mongosh
db.game.createIndex({
    title: "text",
    description: "text",
    genres: "text",
    notes: "text"
})
```

MongoDB text search query example: search "puzzle", filter by platform_id=1, sort results by text relevance and return 4 at most:
```mongosh
db.game.find(
    {
        $text: { $search: "puzzle" },
        platform_id: 1
    },
    { title: 1, score: { $meta: "textScore" }, _id: 0 }
).sort({
    score: { $meta: "textScore" }
}).limit(4)
```

The API search endpoint uses this index with a query similar to above, where `"puzzle"` is replaced by the `query` text argument, `platform_id` is filtered only when the same argument is given, and the `limit` defaults to 10 if the argument is not given.

### Aggregation pipeline examples
$lookup pipeline to combine data from related documents:
> * $lookup uses a field in the collection to find matching documents in another
> * $unwind removes the array wrapper created by $lookup so each match becomes a separate pipeline result with just one nested document
> * $project defines the fields presented in the result
```mongosh
db.game.aggregate([
    { $lookup: {
        from: "platform",
        localField: "platform_id",
        foreignField: "platform_id",
        as: "platform"
    }},
    { $unwind: "$platform" },
    { $lookup: {
        from: "developer",
        localField: "developer_id",
        foreignField: "developer_id",
        as: "developer"
    }},
    { $unwind: "$developer" },
    { $project: {
        _id: 0,
        title: 1,
        release_year: 1,
        platform: "$platform.name",
        developer: "$developer.name"
    }}
])
```
Aggregation pipeline that reports the count of games registered with the same release_year:
> * $match is used to filter the documents that will continue to the next aggregation stage(s)
> * $group combines documents by the group key _id and calculates values 
```mongosh
db.game.aggregate([
    { $match: {
        release_year: 2007
    }},
    { $group: {
        _id: "$platform_id",
        numberOfGames: { $sum: 1 }
    }},
    { $sort: {
        numberOfGames: -1
    }},
    { $project: {
        _id: 0,
        platform_id: "$_id",
        numberOfGames: 1
    }}
])
```

## Backend API endpoints
1. GET /games: return all documents from the game collection
1. GET /games/basic: return games with fewer fields and nested platform data (for home screen)
1. GET /games/full/:id: return game with nested full platform data (for details)
1. GET /games/search?query=...: search games with the text index
1. GET /games/duplicates: return titles registered more than once
1. GET /games/:id: return one game by its _id
1. GET /platforms/stats: return platform names sorted by number of games
1. GET /platforms/:id/games: return all games with this platform_id, sorted by title
1. GET /platforms/:id: return one platform by its platform_id
1. POST /games: add a new game
    
    Users of this application are allowed to register "duplicate" games in their library, since it recognizes the possibility for them to own multiple copies of the same game on different or the same platforms. This way, an user can register different personal notes for each of their copies of a game, for example. This is why the API does not need a duplicate check before adding to the games collection, but it does for other collections with a custom identificator field that are not expected to store duplicates (like the following).
1. POST /platforms: add a new platform
1. PUT /games/:id: change fields of a registered game
1. PUT /platforms/:id: change fields of a registered platform
1. DELETE /games/:id: delete one game


## How to run
<!-- TODO: Steps to import data, set .env, install dependencies, start the backend and open the client -->
1. In MongoDB Atlas:
    * Import `database/*.json`
    * Copy the **connection string** from the project cluster for Driver **Node.js** (Version: latest)
    * Check that the _SECURITY > Network Access > IP Access List_ includes your current IP address or add it
2. Move to backend directory: `cd backend`
3. Copy `.env.example` to `.env` and set `MONGODB_URI` to the copied **connection string**. Replace `<db_password>` with the password for your database user
4. Run `npm install`
5. Run `node server.js`
6. Open client...
