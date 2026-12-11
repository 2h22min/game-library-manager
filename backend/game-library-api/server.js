// Student: A26667

// 1. Load the libraries we installed with npm
const express = require("express");
const { MongoClient, ObjectId } = require("mongodb");

// 2. Create the API application
const app = express();
app.use(express.json());    // read JSON bodies sent with POST and PUT
const PORT = process.env.PORT || 3000;

// 3. Prepare the connection to MongoDB Atlas
if (!process.env.MONGODB_URI) {
    console.error("MONGODB_URI is missing. Start with: node --env-file=.env server.js");
    process.exit(1);
}
const client = new MongoClient(process.env.MONGODB_URI);
let db;

// 4. Test endpoint: is the API running?
app.get("/", (req, res) => {
    res.send("My API is running!");
});

// 5. GET /games: return all documents from the game collection
app.get("/games", async (req, res) => {
    try {
        const games = await db.collection("game").find().toArray();
        res.status(200).json(games);
    } catch (error) {
        console.error(error);
        res.status(500).json(
            { error: "Could not read games from the database" });
    }
});

// GET /games/basic: return games with fewer fields and nested platform data (for home screen)
app.get("/games/basic", async (req, res) => {
    try {
        const games = await db.collection("game").aggregate([
            { $lookup: { from: "platform", localField: "platform_id",
                foreignField: "platform_id", as: "platform" } },
            { $unwind: { path: "$platform", preserveNullAndEmptyArrays: true}},
            { $project: { platform_id: 1, "platform.name": "$platform.name",
                title: 1, genres: 1, notes: 1 } }
        ]).toArray();
        res.status(200).json(games);
    } catch (error) {
        console.error(error);
        res.status(500).json(
            { error: "Could not read games from the database" });
    }
});

// GET /games/full/:id: return game with nested full platform data (for details)
app.get("/games/full/:id", async (req, res) => {
    try {
        if (!ObjectId.isValid(req.params.id)) {
            return res.status(400).json({ error: "Invalid _id"});
        }
        const id = new ObjectId(req.params.id);
        const matches = await db.collection("game").aggregate([
            { $match: { _id: id } },
            { $lookup: { from: "platform", localField: "platform_id",
                foreignField: "platform_id", as: "platform" } },
            { $unwind: { path: "$platform", preserveNullAndEmptyArrays: true}},
            { $project: { title: 1, platform_id: 1, description: 1, genres: 1,
                release_year: 1, notes: 1, platform: "$platform" } }
        ]).toArray();
        if (matches.length == 0) {
            return res.status(404).json({ error : `Game ${id} not found` });
        }
        res.status(200).json(matches[0]);
    } catch (error) {
        console.error(error);
        res.status(500).json(
            { error: "Could not read games from the database" });
    }
});

// 6. GET /games/search?query=...: search games with the text index
app.get("/games/search", async (req, res) => {
    try {
        const query = req.query.query;
        if (typeof query !== "string" || query.trim() === "") {
            return res.status(400).json({ error: "Give a search term, for example /games/search?query=puzzle" });
        }
        const filter = { $text: { $search: query } };
        if (req.query.platform_id !== undefined) {
            const platform_id = Number(req.query.platform_id);
            if (!Number.isInteger(platform_id)) {
                return res.status(400).json(
                    { error: "Platform ID must be a whole number" });
            }
            filter.platform_id = platform_id;
        }
        let limit = 10;
        if (req.query.limit !== undefined) {
            limit = Number(req.query.limit);
            if (!Number.isInteger(limit) || limit < 1 || limit > 50)
                return res.status(400).json(
                    { error: "limit must be a whole number from 1 to 50" })
        }
        const games = await db.collection("game")
            .find(filter, { projection: { score: { $meta: "textScore" } } })
            .sort({ score: { $meta: "textScore" } })
            .limit(limit)
            .toArray();
        res.status(200).json(games);
    } catch (error) {
        console.error(error);
        res.status(500).json({ error: "Could not search the games" });
    }
});

// GET /games/duplicates: return titles registered more than once
app.get("/games/duplicates", async (req, res) => {
    try {
        const games = await db.collection("game").aggregate([
            { $group: { _id: "$title", count: { $sum: 1 },
                platforms: { $sum: "$platform_id"} } }, // TODO: list platform_id
            { $match: { count: { $gt: 1 } }},
            { $project: { _id: 0, title: "$_id", platforms: 1, count: 1 } },
            { $sort: { title: 1 }}
        ]).toArray();
        res.status(200).json(games);
    } catch (error) {
        console.error(error);
        res.status(500).json(
            { error: "Could not read games from the database" });
    }
});

// 7. GET /games/:id: return one game by its _id
app.get("/games/:id", async (req, res) => {
    try {
        if (!ObjectId.isValid(req.params.id)) {
            return res.status(400).json({ error: "Invalid _id"});
        }
        const id = new ObjectId(req.params.id);
        const game = await db.collection("game").findOne({ "_id": id });
        if (!game) {
            return res.status(404).json({ error : `Game ${id} not found` });
        }
        res.status(200).json(game);
    } catch (error) {
        console.error(error);
        res.status(500).json(
            { error: "Could not read the game from the database" });
    }
});

// GET /platforms/stats: return platform names sorted by number of games
app.get("/platforms/stats", async (req, res) => {
    try {
        const platforms = await db.collection("platform").aggregate([
            { $lookup: { from: "game", localField: "platform_id",
                foreignField: "platform_id", as: "game" } },
            { $unwind: { path: "$game", preserveNullAndEmptyArrays: true}},
            { $group: { _id: "$name", numberOfGames: { $sum: 1 } } },   // TODO: fix numberOfGames set as 1 instead of 0
            { $project: { _id: 0, name: "$_id", numberOfGames: 1 } },
            { $sort: { numberOfGames: -1, name: 1 }}
        ]).toArray();
        res.status(200).json(platforms);
    } catch (error) {
        console.error(error);
        res.status(500).json(
            { error: "Could not read the platforms from the database" });
    }
});

// GET /platforms/:id/games: return all games with this platform_id, sorted by title
app.get("/platforms/:id/games", async (req, res) => {
    try {   
        const id = Number(req.params.id);
        if (!Number.isInteger(id)) {
            return res.status(400).json(
                { error: "Platform ID must be a whole number, for example 1" });
        }
        const platformExists = await db.collection("platform")
            .findOne({ platform_id: id }, { projection: { _id: 0 } });
        if (!platformExists) {
            return res.status(404).json({ error: `Platform ${id} not found` });
        }

        const games = await db.collection("game").aggregate([
            { $match: { platform_id: id } },
            { $lookup: { from: "platform", localField: "platform_id",
                foreignField: "platform_id", as: "platform" } },
            { $unwind: { path: "$platform", preserveNullAndEmptyArrays: true}},
            { $project: { platform_id: 1, "platform.name": "$platform.name",
                title: 1, genres: 1, notes: 1 } },
            { $sort: { title: 1 }}
        ]).toArray();
        res.status(200).json(games);
    } catch (error) {
        console.error(error);
        res.status(500).json(
            { error: "Could not read the platform games from the database" });
    }
});

// 8. GET /platforms/:id: return one platform by its platform_id
app.get("/platforms/:id", async (req, res) => {
    try {
        const id = Number(req.params.id);
        if (!Number.isInteger(id)) {
            return res.status(400).json(
                { error: "Platform ID must be a whole number, for example 1" });
        }
        const platform = await db.collection("platform")
            .findOne({ platform_id: id }, { projection: { _id: 0 } });
        if (!platform) {
            return res.status(404).json({ error: `Platform ${id} not found` });
        }
        res.status(200).json(platform);
    } catch (error) {
        console.error(error);
        res.status(500).json(
            { error: "Could not read the platform from the database" });
    }
});

// 9. POST /games: add a new game
app.post("/games", async (req, res) => {
    try {
        const body = req.body || {};
        // Check the data the client sent
        const errors = [];
        if (body.title === undefined) {
            errors.push("title is required and must be text");
        }
        validateGameFields(body, errors);   // check optional fields
        if (errors.length > 0) {
            return res.status(400).json({ errors: errors });
        }

        // Build the new document from the allowed fields only
        const newGame = {
            title: body.title,
            platform_id: body.platform_id || null,
            description: body.description || "",
            genres: body.genres || [],
            release_year: body.release_year || null,
            developer_id: body.developer_id || [],
            notes: body.notes || "",
        };
        
        // Insert it and send it back
        await db.collection("game").insertOne(newGame);
        res.status(201).json(newGame);
    } catch (error) {
        console.error(error);
        res.status(500).json({ error: "Could not add the game" });
    }
});

// POST /platforms: add a new platform
app.post("/platforms", async (req, res) => {
    try {
        const body = req.body || {};
        // Check the data the client sent
        const errors = [];
        if (body.platform_id === undefined) {
            errors.push("platform_id is required and must be a whole number")
        }
        if (body.name === undefined) {
            errors.push("name is required and must be text")
        }
        validatePlatformFields(body, errors);   // check optional fields
        if (errors.length > 0) {
            return res.status(400).json({ errors: errors });
        }

        // The platform_id must not exist yet
        const existing = await db.collection("platform").findOne({
            platform_id: body.platform_id
        });
        if (existing) return res.status(409).json(
            { error: `Platform ${body.platform_id} already exists` });

        // Build the new document from the allowed fields only
        const newPlatform = {
            platform_id: body.platform_id,
            name: body.name,
            URL: body.URL || "",
            notes: body.notes || "",
        };
        
        // Insert it and send it back
        await db.collection("platform").insertOne(newPlatform);
        res.status(201).json(newPlatform);
    } catch (error) {
        console.error(error);
        res.status(500).json({ error: "Could not add the platform" });
    }
});

// PUT /games/:id: change fields of a registered game
app.put("/games/:id", async (req, res) => {
    try {
        if (!ObjectId.isValid(req.params.id)) {
            return res.status(400).json({ error: "Invalid _id"});
        }
        const id = new ObjectId(req.params.id);
        const body = req.body || {};

        // Check only the fields the client sent
        const errors = [];
        validateGameFields(body, errors);
        if (errors.length > 0) {
            return res.status(400).json({ errors: errors });
        }

        // Copy the fields that may be changed into "changes"
        const allowed = ["title", "release_year", "genres", "platform_id", "description", "notes"];
        const changes = {};
        for (const field of allowed) {
            if (body[field] !== undefined) {
                changes[field] = body[field];
            }
        }
        if (Object.keys(changes).length === 0) {
            return res.status(400).json({
                error: "Send at least one field to change: " + allowed.join(", ")
            });
        }
        // Change the game in MongoDB
        const result = await db.collection("game")
            .updateOne({ _id: id }, { $set: changes });
        if (result.matchedCount === 0) {
            return res.status(404).json({ error: `Game ${id} not found` });
        }

        // Send back the game as it is now
        const game = await db.collection("game")
            .findOne({ _id: id });
        res.status(200).json(game);
    } catch (error) {
        console.error(error);
        res.status(500).json({ error: "Could not change the game" });
    }
});

// PUT /platforms/:id: change fields of a registered platform
app.put("/platforms/:id", async (req, res) => {
    try {
        const id = Number(req.params.id);
        if (!Number.isInteger(id)) {
            return res.status(400).json(
                { error: "Platform ID must be a whole number, for example 1" });
        }
        const body = req.body || {};
        const errors = [];
        validatePlatformFields(body, errors);
        if (errors.length > 0) {
            return res.status(400).json({ errors: errors });
        }

        // Set the fields that may be changed
        const allowed = ["name", "URL", "notes"];
        const changes = {};
        for (const field of allowed) {
            if (body[field] !== undefined) {
                changes[field] = body[field];
            }
        }
        if (Object.keys(changes).length === 0) {
            return res.status(400).json({
                error: "Send at least one field to change: " + allowed.join(", ")
            });
        }
        // Change the platform in MongoDB
        const result = await db.collection("platform")
        .updateOne({ platform_id: id }, { $set: changes });
        if (result.matchedCount === 0) {
            return res.status(404).json({ error: `Platform ${id} not found` });
        }

        // Send back the platform as it is now
        const platform = await db.collection("platform")
            .findOne({ platform_id: id });
        res.status(200).json(platform);
    } catch (error) {
        console.error(error);
        res.status(500).json({ error: "Could not change the platform" });
    }
});

// DELETE /games/:id: delete one game
app.delete("/games/:id", async (req, res) => {
    try {
        if (!ObjectId.isValid(req.params.id)) {
            return res.status(400).json({ error: "Invalid _id"});
        }
        const id = new ObjectId(req.params.id);
        const result = await db.collection("game")
            .deleteOne({ _id: id });
        if (result.deletedCount === 0) {
            return res.status(404).json({ error: `Game ${id} not found` });
        }
        res.status(200).json({ message: `Game ${id} deleted` });
    } catch (error) {
        console.error(error);
        res.status(500).json({ error: "Could not delete the game" });
    }
});

function validateGameFields(given, errors) {
    if (given.title !== undefined && 
        (typeof given.title !== "string" || given.title.trim() === "")) {
        errors.push("title must be text and not empty");
    }
    if (given.platform_id !== undefined &&
        (!Number.isInteger(given.platform_id))) {
        errors.push("platform_id must be a whole number");
    }
    if (given.description !== undefined &&
        (typeof given.description !== "string" || given.description.trim() === "")) {
        errors.push("description must be text and not empty");
    }
    if (given.genres !== undefined &&
        (!Array.isArray(given.genres) || given.genres
            .some((genre) => (typeof genre !== "string" || genre.trim() === "")
        ))) {
        errors.push("genres must be an array of not empty text items");
    }
    if (given.release_year !== undefined &&
        (!Number.isInteger(given.release_year) ||
            given.release_year < 1900 || given.release_year > 2222)) {
        errors.push("release_year must be a whole number from 1900 to this year");
    }
    if (given.developer_id !== undefined &&
        (!Array.isArray(given.developer_id) || given.developer_id
            .some((id) => (!Number.isInteger(id))))) {
        errors.push("developer_id must be an array of whole numbers");
    }
    if (given.notes !== undefined &&
        (typeof given.notes !== "string" || given.notes.trim() === "")) {
        errors.push("notes must be text and not empty");
    }
}

function validatePlatformFields(given, errors) {
    if (given.platform_id !== undefined &&
        !Number.isInteger(given.platform_id)) {
        errors.push("platform_id must be a whole number")
    }
    if (given.name !== undefined &&
        (typeof given.name !== "string" || given.name.trim() === "")) {
        errors.push("name must be text and not empty")
    }
    if (given.URL !== undefined &&
        (typeof given.URL !== "string" || given.URL.trim() === "")) {
        errors.push("URL must be text and not empty");
    }
    if (given.notes !== undefined &&
        (typeof given.notes !== "string" || given.notes.trim() === "")) {
        errors.push("notes must be text and not empty");
    }
}

// Connect to Atlas first, then start the API
async function start() {
    await client.connect();
    db = client.db(process.env.DB_NAME); // choose database ("use" in mongosh)
    console.log("Connected to MongoDB Atlas");
    app.listen(PORT, (error) => {
        if (error) {
            console.error("Could not start the API:", error.message);
            process.exit(1);
        }
        console.log(`API running at http://localhost:${PORT}`);
    });
}

start().catch((error) => {
    console.error("Could not connect to MongoDB:", error.message);
    process.exit(1);
});
